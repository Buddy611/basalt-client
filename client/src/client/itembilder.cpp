#include "itembilder.h"
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstring>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <vector>
#include "../gemeinsam/dateien.h"
#include "teile.h"

namespace itembilder {
namespace {
using Microsoft::WRL::ComPtr;

struct Bild { int b = 0, h = 0; std::vector<std::uint32_t> p; };
struct Ort { std::wstring datei; unsigned von = 0, zahl = 0; bool tga = false; };  // Stelle in einem Archiv des Spiels
struct Kachel { Stand stand = Stand::Wartet; std::vector<std::uint32_t> p; };

// Nur der Faden fasst das an
std::unordered_map<std::string, Ort> g_orte;             // „textures/items/apple“ -> Archiv
std::unordered_map<std::string, std::string> g_sortiert; // Wörter eines Itembilds nach dem Alphabet -> Bild
json::Wert g_items, g_gelaende, g_bloecke;
std::vector<std::wstring> g_spielpacks;                  // „vanilla…“, älteste zuerst
ComPtr<IWICImagingFactory> g_wic;

// Gemeinsam mit dem Zeichnen. Nie abgebaut: der Faden läuft bis zum Ende des Spiels
struct Lager { std::mutex sperre; std::unordered_map<std::string, Kachel> kacheln; std::unordered_map<std::string, std::pair<Stand, Textur>> texturen; std::deque<std::string> offen; HANDLE da = CreateEventW(nullptr, FALSE, FALSE, nullptr); std::string fehler; bool laeuft = false; std::wstring feuerPack, klarPack, beinPack; bool beine = false, feuerTief = false, wasser = false, lava = false; };
Lager& lager() { static auto* l = new Lager; return *l; }

// ---------- Dateien des Spiels ----------
std::string stueck(const std::wstring& datei, unsigned von, unsigned zahl) {
    std::string s;
    HANDLE f = CreateFileW(datei.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return s;
    DWORD n = 0;
    if (zahl <= 32u << 20 && SetFilePointer(f, static_cast<LONG>(von), nullptr, FILE_BEGIN) == von) { s.resize(zahl); if (!ReadFile(f, s.data(), zahl, &n, nullptr)) n = 0; s.resize(n); }
    CloseHandle(f);
    return s;
}
unsigned zahlAn(const std::string& s, size_t a) { unsigned z; std::memcpy(&z, s.data() + a, 4); return z; }
// Minecraft schreibt Kommentare und überzählige Kommas in seine JSON-Dateien
json::Wert jsonFrei(const std::string& s) {
    std::string r;
    bool text = false;
    for (size_t i = 0; i < s.size(); ++i) {
        const char c = s[i], d = i + 1 < s.size() ? s[i + 1] : 0;
        if (text) { r += c; if (c == '\\' && d) { r += d; ++i; } else if (c == '"') text = false; continue; }
        if (c == '/' && d == '/') { while (i < s.size() && s[i] != '\n') ++i; continue; }
        if (c == '/' && d == '*') { i = s.find("*/", i + 2); if (i == std::string::npos) break; ++i; continue; }
        if (c == '}' || c == ']') { while (!r.empty() && (static_cast<unsigned char>(r.back()) <= ' ')) r.pop_back(); if (!r.empty() && r.back() == ',') r.pop_back(); }
        text = c == '"';
        r += c;
    }
    json::Wert w;
    if (!json::lesen(r, w)) return json::Wert::neuesObjekt();
    return w;
}
void mische(json::Wert& ziel, const json::Wert* neu) { if (neu && neu->art == json::Wert::Objekt) for (auto& [k, v] : neu->objekt) ziel[k] = v; }
void jsonDatei(const std::string& name, const std::string& s) {
    if (name == "blocks.json") {
        json::Wert w = jsonFrei(s);
        for (auto& [k, v] : w.objekt) if (v.finde("textures") || !g_bloecke.finde(k)) g_bloecke[k] = v;  // spätere Packs ändern manchmal nur den Ton
        return;
    }
    json::Wert* ziel = name == "item_texture.json" ? &g_items : name == "terrain_texture.json" ? &g_gelaende : nullptr;
    if (!ziel) return;
    const json::Wert w = jsonFrei(s);
    mische(*ziel, w.finde("texture_data"));
}
std::string klar(const std::wstring& w) { std::string s; for (wchar_t c : w) s += c < 128 ? static_cast<char>(c) : '?'; return s; }
template <class F> void eintraege(const std::wstring& datei, F&& f) {  // f(Name, Stelle, Länge)
    const std::string kopf = stueck(datei, 0, 16);
    if (kopf.size() < 16 || std::memcmp(kopf.data(), "\x7D\x27\x25\xB1\xA0\x52\x70\x26", 8)) return;
    const unsigned zahl = zahlAn(kopf, 8);
    if (zahlAn(kopf, 12) != 1 || zahl > 20000) return;
    const std::string liste = stueck(datei, 16, zahl * 256);
    for (size_t i = 0; i + 256 <= liste.size(); i += 256) {
        const size_t n = std::min<size_t>(static_cast<unsigned char>(liste[i]), 246);
        const std::string name = liste.substr(i + 1, n);
        f(name, 16 + zahl * 256 + zahlAn(liste, i + 248), zahlAn(liste, i + 252));
    }
}
void archiv(const std::wstring& datei, const std::string& ordner) {
    eintraege(datei, [&](const std::string& name, unsigned von, unsigned laenge) {
        if (name.ends_with(".json")) { if (ordner == "textures") jsonDatei(name, stueck(datei, von, laenge)); }
        else if (name.ends_with(".png") || name.ends_with(".tga")) g_orte[ordner + "/" + name.substr(0, name.size() - 4)] = {datei, von, laenge, name.ends_with(".tga")};
    });
}
void ordnerLesen(const std::wstring& o, const std::string& rel) {
    WIN32_FIND_DATAW d;
    HANDLE f = FindFirstFileW((o + L"\\*").c_str(), &d);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring n = d.cFileName;
        const std::string k = klar(n), hier = rel.empty() ? k : rel + "/" + k;
        if (n[0] == L'.') continue;
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (hier.starts_with("textures")) ordnerLesen(o + L"\\" + n, hier); }
        else if (hier.starts_with("textures") && k.ends_with(".brarchive")) archiv(o + L"\\" + n, hier.substr(0, hier.size() - 10));
    } while (FindNextFileW(f, &d));
    FindClose(f);
}
std::string sortiert(std::string s) {
    std::vector<std::string> w;
    for (size_t i = 0; i <= s.size();) { const size_t e = std::min(s.find('_', i), s.size()); w.push_back(s.substr(i, e - i)); i = e + 1; }
    for (auto& t : w) { if (t == "golden") t = "gold"; else if (t == "wooden") t = "wood"; }
    std::sort(w.begin(), w.end());
    s.clear();
    for (auto& t : w) s += t + "_";
    return s;
}
// Alle mitgelieferten Packs „vanilla…“ der Reihe nach, spätere Fassungen gewinnen wie im Spiel
void verzeichnis() {
    std::wstring o = dateien::umgebung(L"JAVACLIENT_TESTORDNER").empty() ? L"" : dateien::umgebung(L"BASALT_PACKS");
    if (o.empty()) { o = dateien::modulPfad(nullptr); o = o.substr(0, o.find_last_of(L'\\')) + L"\\data\\resource_packs"; }
    std::vector<std::pair<std::vector<int>, std::wstring>> packs;
    WIN32_FIND_DATAW d;
    if (HANDLE f = FindFirstFileW((o + L"\\vanilla*").c_str(), &d); f != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring n = d.cFileName;
            std::vector<int> v;
            if (n != L"vanilla") {
                if (n.size() < 9 || n[7] != L'_' || n.find_first_not_of(L"0123456789.", 8) != std::wstring::npos) continue;
                for (size_t i = 8; i < n.size();) { const size_t e = std::min(n.find(L'.', i), n.size()); v.push_back(_wtoi(n.substr(i, e - i).c_str())); i = e + 1; }
            }
            packs.emplace_back(v, o + L"\\" + n);
        } while (FindNextFileW(f, &d));
        FindClose(f);
    }
    std::sort(packs.begin(), packs.end());
    g_items = g_gelaende = g_bloecke = json::Wert::neuesObjekt();
    for (auto& [v, p] : packs) {
        g_spielpacks.push_back(p);
        for (auto [datei, name] : {std::pair{L"\\blocks.json", "blocks.json"}, {L"\\textures\\item_texture.json", "item_texture.json"}, {L"\\textures\\terrain_texture.json", "terrain_texture.json"}})
            if (std::string s; dateien::gibtEs(p + datei) && dateien::lesen(p + datei, s)) jsonDatei(name, s);
        ordnerLesen(p + L"\\__brarchive", "");
    }
    for (auto& [k, ort] : g_orte) if (k.starts_with("textures/items/") && !k.ends_with("_mers")) g_sortiert.emplace(sortiert(k.substr(15)), k);
}

// ---------- Bilder ----------
bool tgaLesen(const std::string& s, Bild& b) {  // ohne Farbtabelle, mit oder ohne Lauflängen
    if (s.size() < 18) return false;
    auto z = [&](size_t i) { return static_cast<int>(static_cast<unsigned char>(s[i])); };
    const int art = z(2), bit = z(16) / 8;
    b.b = z(12) | z(13) << 8; b.h = z(14) | z(15) << 8;
    if ((art != 2 && art != 10) || z(1) || (bit != 3 && bit != 4) || b.b <= 0 || b.h <= 0 || b.b > 1024 || b.h > 8192) return false;
    const size_t zahl = static_cast<size_t>(b.b) * static_cast<size_t>(b.h), n = static_cast<size_t>(bit);
    b.p.assign(zahl, 0);
    size_t q = 18 + static_cast<size_t>(z(0)), i = 0;
    auto punkt = [&] { const unsigned w = static_cast<unsigned>(z(q + 2) | z(q + 1) << 8 | z(q) << 16) | static_cast<unsigned>(bit == 4 ? z(q + 3) : 255) << 24; return w; };
    const bool oben = z(17) & 0x20;
    auto setze = [&](unsigned w) { const size_t y = i / static_cast<size_t>(b.b), x = i % static_cast<size_t>(b.b); b.p[(oben ? y : static_cast<size_t>(b.h) - 1 - y) * static_cast<size_t>(b.b) + x] = w; ++i; };
    while (i < zahl) {
        if (art == 2) { if (q + n > s.size()) return false; setze(punkt()); q += n; continue; }
        if (q >= s.size()) return false;
        const int k = z(q++), lang = (k & 127) + 1;
        if (k & 128) { if (q + n > s.size()) return false; const unsigned w = punkt(); for (int j = 0; j < lang && i < zahl; ++j) setze(w); q += n; }
        else for (int j = 0; j < lang && i < zahl; ++j) { if (q + n > s.size()) return false; setze(punkt()); q += n; }
    }
    return true;
}
bool pngLesen(std::string& s, Bild& b) {
    ComPtr<IWICStream> strom; ComPtr<IWICBitmapDecoder> leser; ComPtr<IWICBitmapFrameDecode> bild; ComPtr<IWICFormatConverter> um;
    UINT w = 0, h = 0;
    if (FAILED(g_wic->CreateStream(&strom)) || FAILED(strom->InitializeFromMemory(reinterpret_cast<BYTE*>(s.data()), static_cast<DWORD>(s.size()))) ||
        FAILED(g_wic->CreateDecoderFromStream(strom.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &leser)) || FAILED(leser->GetFrame(0, &bild)) || FAILED(g_wic->CreateFormatConverter(&um)) ||
        FAILED(um->Initialize(bild.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(um->GetSize(&w, &h)) || !w || !h || w > 1024 || h > 8192) return false;
    b.b = static_cast<int>(w); b.h = static_cast<int>(h);
    b.p.resize(static_cast<size_t>(w) * h);
    return SUCCEEDED(um->CopyPixels(nullptr, w * 4, w * h * 4, reinterpret_cast<BYTE*>(b.p.data())));
}
bool lade(const std::string& pfad, Bild& b, bool ganz = false) {
    const auto o = g_orte.find(pfad);
    if (o == g_orte.end()) return false;
    std::string s = stueck(o->second.datei, o->second.von, o->second.zahl);
    if (s.size() != o->second.zahl || !(o->second.tga ? tgaLesen(s, b) : pngLesen(s, b))) return false;
    if (b.h > b.b && !ganz) b.h = b.b;  // bewegte Bilder liegen untereinander, das erste reicht
    return true;
}
std::uint32_t punkt(const Bild& b, float u, float v) {
    const int x = std::clamp(static_cast<int>(u * static_cast<float>(b.b)), 0, b.b - 1), y = std::clamp(static_cast<int>(v * static_cast<float>(b.h)), 0, b.h - 1);
    return b.p[static_cast<size_t>(y) * static_cast<size_t>(b.b) + static_cast<size_t>(x)];
}
std::uint32_t dunkler(std::uint32_t f, unsigned mal) { return (f & 0xFF000000u) | (f & 255) * mal / 255 | (f >> 8 & 255) * mal / 255 << 8 | (f >> 16 & 255) * mal / 255 << 16; }
void flach(const Bild& b, std::vector<std::uint32_t>& aus) {
    for (int y = 0; y < kKante; ++y) for (int x = 0; x < kKante; ++x) aus[static_cast<size_t>(y * kKante + x)] = punkt(b, (static_cast<float>(x) + .5f) / kKante, (static_cast<float>(y) + .5f) / kKante);
}
// Block schräg von oben, aus einzelnen Quadern. Maße in Pixeln (16 = ganzer Block), y ist oben
struct Ausschnitt { float u0 = 0, v0 = 0, u1 = 0, v1 = 0; };  // Stelle im Bild, leer = dort, wo der Quader im Block sitzt
struct Quader { float von[3], bis[3]; Ausschnitt oben{}, links{}, rechts{}; bool obenWieSeite = false; };
struct Form { std::vector<Quader> teile; float breite = 16; bool innen = false; };  // breite = Pixel des ganzen Bilds, innen = auch Rückseiten zeigen
void block(const Bild& oben, const Bild& links, const Bild& rechts, const Form& form, std::vector<std::uint32_t>& aus) {
    for (int y = 0; y < kKante; ++y) for (int x = 0; x < kKante; ++x) {
        // Bildpunkt: a = x - z, s = 7 (x + z) - 16 y. Entlang der Blickrichtung wachsen x und z gleich schnell, y mit 14/16
        const float a = (static_cast<float>(x) + .5f - 16) / 14, s = static_cast<float>(y) + .5f - 17;
        const float p[3]{(s / 7 + a) * 8, 0, (s / 7 - a) * 8}, d[3]{1, .875f, 1};
        float nah = -1000;
        std::uint32_t f = 0;
        for (auto& q : form.teile) {
            float rein = -1000, raus = 1000;
            int vorn = 1, hinten = 1;
            for (int i = 0; i < 3; ++i) {
                if (const float t = (q.von[i] - p[i]) / d[i]; t > rein) { rein = t; hinten = i; }
                if (const float t = (q.bis[i] - p[i]) / d[i]; t < raus) { raus = t; vorn = i; }
            }
            if (raus <= rein) continue;
            auto male = [&](float tiefe, int achse) {
                if (tiefe <= nah) return;
                const float o[3]{p[0] + tiefe * d[0], p[1] + tiefe * d[1], p[2] + tiefe * d[2]};
                const Bild& b = achse == 1 ? (q.obenWieSeite ? links : oben) : achse == 2 ? links : rechts;
                const Ausschnitt& w = achse == 1 ? q.oben : achse == 2 ? q.links : q.rechts;
                float u = achse == 0 ? 16 - o[2] : o[0], v = achse == 1 ? o[2] : 16 - o[1];
                if (w.u1 > 0) {
                    const float u0 = achse == 0 ? 16 - q.bis[2] : q.von[0], ub = achse == 0 ? q.bis[2] - q.von[2] : q.bis[0] - q.von[0];
                    const float v0 = achse == 1 ? q.von[2] : 16 - q.bis[1], vb = achse == 1 ? q.bis[2] - q.von[2] : q.bis[1] - q.von[1];
                    u = w.u0 + (u - u0) / ub * (w.u1 - w.u0); v = w.v0 + (v - v0) / vb * (w.v1 - w.v0);
                }
                const std::uint32_t t = punkt(b, u / form.breite, v / form.breite * static_cast<float>(b.b) / static_cast<float>(b.h));
                if (t >> 24) { f = achse == 1 ? t : dunkler(t, achse == 2 ? 205 : 155); nah = tiefe; }
            };
            male(raus, vorn);
            if (form.innen) male(rein, hinten);
        }
        aus[static_cast<size_t>(y * kKante + x)] = f;
    }
}
Form formVon(const std::string& n) {  // ohne Teile = ganzer Block
    auto ende = [&](const char* e) { return n.ends_with(e); };
    auto hoch = [](float h) { return Form{{{{0, 0, 0}, {16, h, 16}}}}; };
    if (ende("carpet") || ende("_pressure_plate") || n == "snow_layer") return hoch(1.6f);
    if (ende("_slab") && n.find("double") == std::string::npos) return hoch(8);
    if (ende("_stairs")) return {{{{0, 0, 0}, {16, 8, 16}}, {{0, 8, 0}, {8, 16, 16}}}};
    if (ende("trapdoor")) return hoch(3);
    if (ende("_button")) return {{{{5, 6, 6}, {11, 10, 10}}}};
    if (ende("_wall")) return {{{{4, 0, 4}, {12, 16, 12}}, {{5, 0, 0}, {11, 13, 16}}}};
    if (ende("_fence")) return {{{{6, 0, 0}, {10, 16, 4}}, {{6, 0, 12}, {10, 16, 16}}, {{7, 12, 4}, {9, 15, 12}}, {{7, 6, 4}, {9, 9, 12}}}};
    if (ende("fence_gate")) return {{{{7, 5, 0}, {9, 16, 2}}, {{7, 5, 14}, {9, 16, 16}}, {{7, 12, 2}, {9, 15, 14}}, {{7, 6, 2}, {9, 9, 14}}, {{7, 8, 6}, {9, 13, 10}}}};
    if (ende("anvil")) return {{{{2, 0, 2}, {14, 4, 14}, {}, {}, {}, true}, {{4, 4, 3}, {12, 5, 13}, {}, {}, {}, true}, {{6, 5, 4}, {10, 10, 12}, {}, {}, {}, true}, {{3, 10, 0}, {13, 16, 16}}}};
    if (ende("lightning_rod")) return {{{{7, 0, 7}, {9, 12, 9}, {0, 4, 2, 6}, {0, 4, 2, 16}, {0, 4, 2, 16}}, {{6, 12, 6}, {10, 16, 10}, {0, 0, 4, 4}, {0, 0, 4, 4}, {0, 0, 4, 4}}}};
    if (ende("sculk_sensor")) return hoch(8);
    if (n.starts_with("daylight_detector")) return hoch(6);
    if (ende("azalea") || n == "scaffolding") { Form f = hoch(16); f.innen = true; return f; }
    if (ende("_head") || ende("_skull") || n == "skull") {  // Bild der Figur, 64 Pixel breit
        const float b = n == "piglin_head" ? 10.f : 8.f;
        return {{{{8 - b / 2, 0, 4}, {8 + b / 2, 8, 12}, {8, 0, 8 + b, 8}, {8, 8, 8 + b, 16}, {0, 8, 8, 16}}}, 64};
    }
    static const std::unordered_map<std::string, Form> kEinzeln{
        {"heavy_core", {{{{4, 0, 4}, {12, 8, 12}, {0, 0, 8, 8}, {0, 8, 8, 16}, {0, 8, 8, 16}}}}},
        {"end_rod", {{{{6, 0, 6}, {10, 1, 10}, {2, 2, 6, 6}, {2, 6, 6, 7}, {2, 6, 6, 7}}, {{7, 1, 7}, {9, 16, 9}, {2, 0, 4, 2}, {0, 0, 2, 15}, {0, 0, 2, 15}}}}},
        {"conduit", {{{{5, 5, 5}, {11, 11, 11}, {6, 0, 12, 6}, {0, 6, 6, 12}, {6, 6, 12, 12}}}, 24}},
        {"cactus", {{{{1, 0, 1}, {15, 16, 15}}}}},
        {"decorated_pot", {{{{1, 0, 1}, {15, 16, 15}, {}, {}, {}, true}}}},
        {"enchanting_table", {{{{0, 0, 0}, {16, 12, 16}}}}},
        {"stonecutter_block", {{{{0, 0, 0}, {16, 9, 16}}}}},
        {"grindstone", {{{{4, 4, 2}, {12, 16, 14}, {0, 0, 8, 12}, {0, 0, 8, 12}, {0, 0, 12, 12}}}}},
        {"lectern", {{{{0, 0, 0}, {16, 2, 16}}, {{4, 2, 4}, {12, 14, 12}}, {{0, 12, 1}, {16, 16, 15}}}}},
        {"dragon_egg", {{{{6, 15, 6}, {10, 16, 10}}, {{5, 13, 5}, {11, 15, 11}}, {{3, 11, 3}, {13, 13, 13}}, {{2, 8, 2}, {14, 11, 14}}, {{1, 3, 1}, {15, 8, 15}}, {{2, 1, 2}, {14, 3, 14}}, {{3, 0, 3}, {13, 1, 13}}}}}};
    const auto f = kEinzeln.find(n);
    return f == kEinzeln.end() ? Form{} : f->second;
}

// ---------- Vom Namen zum Bild ----------
std::string pfadVon(const json::Wert* e) {  // Eintrag aus item_texture/terrain_texture
    const json::Wert* t = e ? e->finde("textures") : nullptr;
    if (t && t->art == json::Wert::Liste) t = t->liste.empty() ? nullptr : &t->liste[0];
    if (!t) return "";
    if (t->art == json::Wert::Text) return t->t;
    if (const json::Wert* v = t->finde("variations"); v && !v->liste.empty()) return v->liste[0].text("path");
    return t->text("path");
}
std::string itemBild(const std::string& n) {
    static const std::unordered_map<std::string, const char*> kAnders{
        {"beef", "beef_raw"}, {"chicken", "chicken_raw"}, {"porkchop", "porkchop_raw"}, {"rabbit", "rabbit_raw"}, {"mutton", "mutton_raw"}, {"clock", "clock_item"}, {"compass", "compass_item"}, {"recovery_compass", "recovery_compass_item"},
        {"lodestone_compass", "lodestonecompass_item"}, {"minecart", "minecart_normal"}, {"book", "book_normal"}, {"bow", "bow_standby"}, {"crossbow", "crossbow_standby"}, {"fishing_rod", "fishing_rod_uncast"}, {"redstone", "redstone_dust"},
        {"slime_ball", "slimeball"}, {"glistering_melon_slice", "melon_speckled"}, {"melon_slice", "melon"}, {"glass_bottle", "potion_bottle_empty"}, {"potion", "potion_bottle_drinkable"}, {"splash_potion", "potion_bottle_splash"},
        {"lingering_potion", "potion_bottle_lingering"}, {"sugar_cane", "reeds"}, {"firework_rocket", "fireworks"}, {"firework_star", "fireworks_charge"}, {"fire_charge", "fireball"}, {"totem_of_undying", "totem"}, {"cod", "fish_raw"},
        {"cooked_cod", "fish_cooked"}, {"salmon", "fish_salmon_raw"}, {"cooked_salmon", "fish_salmon_cooked"}, {"tropical_fish", "fish_clownfish_raw"}, {"pufferfish", "fish_pufferfish_raw"}, {"oak_sign", "sign"}, {"oak_door", "door_wood"},
        {"wooden_door", "door_wood"}, {"bone_meal", "dye_powder_white"}, {"lapis_lazuli", "dye_powder_blue"}, {"ink_sac", "dye_powder_black"}, {"cocoa_beans", "dye_powder_brown"}, {"glow_ink_sac", "dye_powder_glow"}, {"nether_brick", "netherbrick"},
        {"bed", "bed_red"}, {"bucket", "bucket_empty"}, {"map", "map_filled"}, {"filled_map", "map_filled"}, {"enchanted_golden_apple", "apple_golden"}, {"wind_charge", "wind_charge"}, {"tnt_minecart", "minecart_tnt"}, {"light_gray_bed", "bed_silver"}};
    auto gibt = [](const std::string& p) { return g_orte.contains(p); };
    const std::string o = "textures/items/";
    if (const auto a = kAnders.find(n); a != kAnders.end() && gibt(o + a->second)) return o + a->second;
    if (n.ends_with("_dye")) for (const char* e : {"_new", ""}) if (const std::string p = o + "dye_powder_" + n.substr(0, n.size() - 4) + e; gibt(p)) return p;
    if (n.starts_with("music_disc_") && gibt(o + "record_" + n.substr(11))) return o + "record_" + n.substr(11);
    if (gibt(o + n)) return o + n;
    if (const std::string p = pfadVon(g_items.finde(n)); gibt(p)) return p;
    const auto s = g_sortiert.find(sortiert(n));
    return s == g_sortiert.end() ? "" : s->second;
}
bool blockBild(const std::string& n, std::vector<std::uint32_t>& aus) {
    static const std::unordered_map<std::string, const char*> kAlt{  // blocks.json benutzt hier noch alte Namen
        {"grass_block", "grass"}, {"sea_lantern", "seaLantern"}, {"oak_button", "wooden_button"}, {"nether_bricks", "nether_brick"}, {"terracotta", "hardened_clay"}, {"iron_chain", "chain"}, {"lily_pad", "waterlily"},
        {"jack_o_lantern", "lit_pumpkin"}, {"oak_fence_gate", "fence_gate"}, {"oak_trapdoor", "trapdoor"}, {"dirt_path", "grass_path"}, {"stone_block_slab", "smooth_stone_slab"}};
    static const std::unordered_map<std::string, const char*> kKopf{{"skeleton_skull", "skeleton/skeleton"}, {"skull", "skeleton/skeleton"}, {"wither_skeleton_skull", "skeleton/wither_skeleton"}, {"zombie_head", "zombie/zombie"},
        {"creeper_head", "creeper/creeper"}, {"player_head", "steve"}, {"piglin_head", "piglin/piglin"}};
    static const std::unordered_map<std::string, const char*> kFlach{  // Minecraft zeigt hier nur das Bild, keinen Block
        {"big_dripleaf", "big_dripleaf_top"}, {"rail", "rail_normal"}, {"golden_rail", "rail_golden"}, {"detector_rail", "rail_detector"}, {"activator_rail", "rail_activator"}};
    if (n == "dragon_head") return false;  // zu verwinkelt, dafür steht der Name da
    if (const auto k = kKopf.find(n); k != kKopf.end()) { Bild kopf; if (!lade(std::string("textures/entity/") + k->second, kopf)) return false; block(kopf, kopf, kopf, formVon(n), aus); return true; }
    if (const auto k = kFlach.find(n); k != kFlach.end()) if (Bild k2; lade(std::string("textures/blocks/") + k->second, k2)) { flach(k2, aus); return true; }
    const auto alt = kAlt.find(n);
    const json::Wert* e = g_bloecke.finde(n);
    if (!e && alt != kAlt.end()) e = g_bloecke.finde(alt->second);
    const json::Wert* t = e ? e->finde("carried_textures") : nullptr;
    if (!t && e) t = e->finde("textures");
    if (!t) return false;
    auto name = [&](std::initializer_list<const char*> k) -> std::string { if (t->art == json::Wert::Text) return t->t; for (auto* s : k) if (auto f = t->text(s); !f.empty()) return f; return ""; };
    std::string oben = pfadVon(g_gelaende.finde(name({"up", "side", "south"})));
    std::string seite = pfadVon(g_gelaende.finde(name({"south", "side", "north", "east", "up"}))), rechts = pfadVon(g_gelaende.finde(name({"north", "side", "east", "south", "up"})));
    if (n == "pumpkin") seite = rechts;  // das Gesicht hat nur der geschnitzte
    if (n.ends_with("azalea")) seite = rechts = "textures/blocks/" + n + "_side";
    if (n.ends_with("sculk_sensor")) { oben = "textures/blocks/sculk_sensor_top"; seite = rechts = "textures/blocks/sculk_sensor_side"; }
    if (n == "grindstone") seite = rechts = "textures/blocks/grindstone_side";
    for (auto* p : {&seite, &rechts}) if (*p == "textures/blocks/grass_side") *p += "_carried";  // das andere färbt Minecraft erst je nach Biom ein
    Bild a, b, c;
    if (!lade(oben, a) || !lade(seite, b)) return false;
    if (!lade(rechts, c)) c = b;
    Form form = formVon(n);
    auto hat = [&](const char* w) { return n.find(w) != std::string::npos; };
    size_t leer = 0;
    for (size_t i = 0; i < static_cast<size_t>(b.b) * static_cast<size_t>(b.h); ++i) leer += !(b.p[i] >> 24);
    const bool luecken = leer * 8 > static_cast<size_t>(b.b) * static_cast<size_t>(b.h);
    const bool pflanze = hat("_roots") ? !hat("mangrove") && !hat("dirt") : n == "pointed_dripstone" || n == "sulfur_spike" || n == "small_dripleaf_block";
    if (n.ends_with("glass_pane") || pflanze || (luecken && n.starts_with("bamboo_fence")) || (oben == seite && form.teile.empty() && luecken && !hat("glass") && !hat("leaves") && !hat("grate") && !hat("spawner"))) { flach(b, aus); return true; }
    if (form.teile.empty()) form.teile = {{{0, 0, 0}, {16, 16, 16}}};
    block(a, b, c, form, aus);
    return true;
}
bool baue(const std::string& kennung, std::vector<std::uint32_t>& aus) {
    const size_t p = kennung.find(':');
    const std::string n = p == std::string::npos ? kennung : kennung.substr(p + 1);
    aus.assign(static_cast<size_t>(kKante) * kKante, 0);
    Bild b;
    if (kennung.starts_with("textures/")) {
        const size_t r = kennung.find('#');
        if (!lade(kennung.substr(0, r), b, true)) return false;
        for (int y = 0; y < std::min(b.h, kKante); ++y) for (int x = 0; x < std::min(b.b, kKante); ++x) {
            const std::uint32_t f = b.p[static_cast<size_t>(y) * static_cast<size_t>(b.b) + static_cast<size_t>(x)];
            aus[static_cast<size_t>(y * kKante + x)] = r == std::string::npos || ((f & 255) > 200 && f >> 24 > 200) ? f : 0;
        }
        return true;
    }
    if (lade(itemBild(n), b)) {
        if (n.starts_with("leather_")) for (auto& f : b.p) {  // Leder ist grau gespeichert, fast durchsichtige Punkte sind schon fertig gefärbt
            const unsigned a = f >> 24;
            if (a == 255) f = 0xFF000000u | (f & 255) * 160 / 255 | (f >> 8 & 255) * 101 / 255 << 8 | (f >> 16 & 255) * 64 / 255 << 16;
            else if (a) f |= 0xFF000000u;
        }
        flach(b, aus);
        return true;
    }
    return blockBild(n, aus);
}

// ---------- Niedriges Feuer ----------
// Das Feuer vor den Augen ist das Bild des Feuerblocks. Aus dem Bild des installierten Spiels entsteht eins, bei dem die Flammen tiefer sitzen
constexpr const char* kFeuer[]{"fire_0", "fire_1", "soul_fire_0", "soul_fire_1"};
std::wstring feuerDatei(const std::wstring& pack, const char* n) { const std::string s = n; return pack + L"\\textures\\blocks\\" + std::wstring(s.begin(), s.end()) + L".png"; }
bool pngSchreiben(const std::wstring& datei, Bild& b) {
    const std::wstring neu = datei + L".neu";
    {
        ComPtr<IWICStream> strom; ComPtr<IWICBitmapEncoder> ganz; ComPtr<IWICBitmapFrameEncode> bild; ComPtr<IWICBitmap> quelle;
        const UINT w = static_cast<UINT>(b.b), h = static_cast<UINT>(b.h);
        if (FAILED(g_wic->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppRGBA, w * 4, w * h * 4, reinterpret_cast<BYTE*>(b.p.data()), &quelle)) ||
            FAILED(g_wic->CreateStream(&strom)) || FAILED(strom->InitializeFromFilename(neu.c_str(), GENERIC_WRITE)) || FAILED(g_wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &ganz)) ||
            FAILED(ganz->Initialize(strom.Get(), WICBitmapEncoderNoCache)) || FAILED(ganz->CreateNewFrame(&bild, nullptr)) || FAILED(bild->Initialize(nullptr)) ||
            FAILED(bild->WriteSource(quelle.Get(), nullptr)) || FAILED(bild->Commit()) || FAILED(ganz->Commit())) return false;
    }
    return MoveFileExW(neu.c_str(), datei.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
bool feuerBauen(const std::wstring& pack) {
    CreateDirectoryW((pack + L"\\textures\\blocks").c_str(), nullptr);
    for (auto* n : kFeuer) {
        Bild b;
        if (!lade(std::string("textures/blocks/") + n, b, true) || b.h % b.b) return false;
        const size_t breit = static_cast<size_t>(b.b), weg = breit * 9 / 16;  // so viele Zeilen rutschen unten hinaus
        std::vector<std::uint32_t> neu(b.p.size(), 0);
        for (size_t y = 0; y < static_cast<size_t>(b.h); ++y) if (y % breit >= weg) std::copy_n(&b.p[(y - weg) * breit], breit, &neu[y * breit]);
        b.p = std::move(neu);
        if (!pngSchreiben(feuerDatei(pack, n), b)) return false;
    }
    return true;
}
bool feuerDa(const std::wstring& pack) { for (auto* n : kFeuer) if (!dateien::gibtEs(feuerDatei(pack, n))) return false; return true; }
void feuer(const std::wstring& pack, bool tief) {
    if (tief && feuerDa(pack)) return;
    std::string grund;
    bool gut = !tief;
    if (tief && !teile::geschuetzt([&] { gut = feuerBauen(pack); }, grund)) gut = false;
    if (!tief || !gut) for (auto* n : kFeuer) DeleteFileW(feuerDatei(pack, n).c_str());  // nie halb
    dateien::log(dateien::datenOrdner(), !gut ? "Niedriges Feuer: Bilder nicht erzeugt " + grund : tief ? "Niedriges Feuer: Bilder ins Pack gelegt" : "Niedriges Feuer: aus");
}

// ---------- Klares Wasser, klare Lava ----------
// Wie weit man unter Wasser und in Lava sieht, steht in Minecrafts Nebel-Dateien. Daraus entstehen Fassungen, in denen nur diese Weiten anders sind.
// Nebel mit der Kennung „minecraft:…“ übersieht Minecraft in Packs. Unsere heißen deshalb „basalt:…“, und jedes Biom bekommt eine Datei, die darauf zeigt
std::wstring breitText(const std::string& s) { return std::wstring(s.begin(), s.end()); }
constexpr const char* kWasser[]{"water_still_grey", "water_flow_grey"};
void jsonWeg(const std::wstring& ordner) {
    WIN32_FIND_DATAW d;
    const HANDLE f = FindFirstFileW((ordner + L"\\*.json").c_str(), &d);
    if (f == INVALID_HANDLE_VALUE) return;
    do DeleteFileW((ordner + L"\\" + d.cFileName).c_str());
    while (FindNextFileW(f, &d));
    FindClose(f);
}
bool klarBauen(const std::wstring& pack, bool wasser, bool lava) {
    struct Nebel { std::string name; json::Wert w; };
    std::unordered_map<std::string, Nebel> alle, biom;  // die neueste Fassung gilt, wie im Spiel
    for (auto& p : g_spielpacks) {
        const std::wstring datei = p + L"\\__brarchive\\fogs.brarchive";
        if (dateien::gibtEs(datei)) eintraege(datei, [&](const std::string& name, unsigned von, unsigned laenge) {
            json::Wert w = jsonFrei(stueck(datei, von, laenge));
            const json::Wert* s = w.finde("minecraft:fog_settings");
            const json::Wert* b = s ? s->finde("description") : nullptr;
            if (b && name.find_first_of("/\\:") == std::string::npos) alle[b->text("identifier")] = {name, std::move(w)};
        });
        const std::wstring biome = p + L"\\__brarchive\\biomes.brarchive";
        if (dateien::gibtEs(biome)) eintraege(biome, [&](const std::string& name, unsigned von, unsigned laenge) {
            if (!name.ends_with(".client_biome.json") || name.find_first_of("/\\:") != std::string::npos) return;
            json::Wert w = jsonFrei(stueck(biome, von, laenge));
            const json::Wert* s = w.finde("minecraft:client_biome");
            const json::Wert* b = s ? s->finde("description") : nullptr;
            std::string id = b ? b->text("identifier") : "";
            if (id.starts_with("minecraft:")) id.erase(0, 10);
            if (!id.empty()) biom[id] = {name, std::move(w)};
        });
    }
    if (!alle.contains("minecraft:fog_default") || biom.empty()) return false;
    const json::Wert grund = alle["minecraft:fog_default"].w["minecraft:fog_settings"]["distance"];
    auto unsere = [](const std::string& kennung) { return "basalt" + kennung.substr(kennung.find(':')); };
    const std::wstring ordner = pack + L"\\fogs";
    CreateDirectoryW(ordner.c_str(), nullptr);
    for (auto& [kennung, n] : alle) {
        if (!kennung.starts_with("minecraft:")) continue;
        n.w["minecraft:fog_settings"]["description"]["identifier"] = json::Wert(unsere(kennung));
        auto& weiten = n.w["minecraft:fog_settings"]["distance"];
        auto setze = [&](const char* wo, double von, double bis) {
            if (!weiten.finde(wo)) { if (const json::Wert* g = grund.finde(wo)) weiten[wo] = *g; else return; }  // steht es nicht dabei, gilt der Grundnebel
            auto& w = weiten[wo];
            w["fog_start"] = json::Wert(von); w["fog_end"] = json::Wert(bis); w["render_distance_type"] = json::Wert("fixed");
            w.objekt.erase("transition_fog");  // sonst klart es erst nach einer halben Minute auf
        };
        if (wasser) setze("water", 32, 256);
        if (lava) { setze("lava", 0, 24); setze("lava_resistance", 4, 48); }
        if (!dateien::jsonSchreiben(ordner + L"\\" + breitText(n.name), n.w)) return false;
    }
    const std::wstring biome = pack + L"\\biomes";
    CreateDirectoryW(biome.c_str(), nullptr);
    for (auto& [id, n] : biom) {  // ganze Datei des Spiels, damit Farben von Wasser, Gras und Himmel bleiben
        auto& teile = n.w["minecraft:client_biome"]["components"];
        const json::Wert* f = teile.finde("minecraft:fog_appearance");
        const std::string alt = f ? f->text("fog_identifier") : "";
        teile["minecraft:fog_appearance"]["fog_identifier"] = json::Wert(unsere(alle.contains(alt) && alt.starts_with("minecraft:") ? alt : "minecraft:fog_default"));
        if (!dateien::jsonSchreiben(biome + L"\\" + breitText(n.name), n.w)) return false;
    }
    if (!wasser) return true;
    CreateDirectoryW((pack + L"\\textures\\blocks").c_str(), nullptr);
    for (auto* n : kWasser) {  // Oberfläche: gleiche Farbe, gut halb so deckend
        Bild b;
        if (!lade(std::string("textures/blocks/") + n, b, true)) return false;
        for (auto& f : b.p) f = (f & 0xFFFFFFu) | (f >> 24) * 55 / 100 << 24;
        if (!pngSchreiben(feuerDatei(pack, n), b)) return false;
    }
    return true;
}
void klar(const std::wstring& pack, bool wasser, bool lava) {
    // Merker: Wunsch und Fassung des Spiels. Nach einem Minecraft-Update entstehen die Dateien neu
    const std::wstring merker = pack + L"\\klar.txt";
    const std::string soll = std::string("2 ") + (wasser ? "wasser " : "") + (lava ? "lava " : "") + dateien::kennung(dateien::modulPfad(nullptr));
    std::string ist, grund;
    if ((wasser || lava) && dateien::lesen(merker, ist) && ist == soll) return;
    auto weg = [&] { DeleteFileW(merker.c_str()); jsonWeg(pack + L"\\fogs"); jsonWeg(pack + L"\\biomes"); for (auto* n : kWasser) DeleteFileW(feuerDatei(pack, n).c_str()); };
    weg();
    if (!wasser && !lava) { dateien::log(dateien::datenOrdner(), "Klares Wasser und klare Lava: aus"); return; }
    bool gut = false;
    if (!teile::geschuetzt([&] { gut = klarBauen(pack, wasser, lava); }, grund)) gut = false;
    if (gut) gut = dateien::schreiben(merker, soll);
    if (!gut) weg();  // nie halb
    dateien::log(dateien::datenOrdner(), gut ? std::string("Klar ins Pack gelegt:") + (wasser ? " Wasser" : "") + (lava ? " Lava" : "") : "Klares Wasser, klare Lava: Dateien nicht erzeugt " + grund);
}

// ---------- Beine beim Springen ----------
// Minecraft hält den Beinschwung der eigenen Figur an, solange man die Sprungtaste hält (MCPE-31931). Unsere Fassung der Spieler-Datei rechnet den Schwung
// dann aus der wirklichen Bewegung weiter. Wo Minecraft selbst richtig rechnet, also bei anderen Spielern, kommt nichts dazu
constexpr const wchar_t* kBeinDatei = L"\\entity\\player.entity.json";
bool beineBauen(const std::wstring& pack) {
    json::Wert neueste;
    bool da = false;
    for (auto& p : g_spielpacks) {
        const std::wstring datei = p + L"\\__brarchive\\entity.brarchive";
        if (dateien::gibtEs(datei)) eintraege(datei, [&](const std::string&, unsigned von, unsigned laenge) {
            const std::string t = stueck(datei, von, laenge);
            if (t.find("\"minecraft:player\"") == std::string::npos) return;
            json::Wert w = jsonFrei(t);
            const json::Wert* s = w.finde("minecraft:client_entity");
            const json::Wert* b = s ? s->finde("description") : nullptr;
            if (b && b->text("identifier") == "minecraft:player") { neueste = std::move(w); da = true; }
        });
    }
    if (!da) return false;
    auto& skripte = neueste["minecraft:client_entity"]["description"]["scripts"];
    auto &anfang = skripte["initialize"].liste, &vorher = skripte["pre_animation"].liste;
    const std::string weg = "query.modified_distance_moved", tempo = "query.modified_move_speed";
    for (size_t i = 0; i < vorher.size(); ++i) {
        std::string z = vorher[i].t;
        const size_t a = z.find(weg), b = z.find(tempo);
        if (z.find(".tcos0") == std::string::npos || a == std::string::npos || b == std::string::npos || b < a) continue;
        z.replace(b, tempo.size(), "(" + tempo + " + v.basalt_mehr)");
        z.replace(a, weg.size(), "(" + weg + " + v.basalt_weg)");
        vorher[i] = json::Wert(z);
        const char* dazu[]{
            "v.basalt_soll = (query.is_riding || query.is_gliding || query.is_swimming || query.is_sleeping || !query.is_alive) ? 0.0 : math.min(4.0 * math.sqrt(math.pow(query.position_delta(0), 2.0) + math.pow(query.position_delta(2), 2.0)), 1.0);",
            "v.basalt_tempo = v.basalt_tempo + (v.basalt_soll - v.basalt_tempo) * math.min(query.delta_time * 8.0, 1.0);",
            "v.basalt_mehr = math.max(v.basalt_tempo - 0.1 - query.modified_move_speed, 0.0);",
            "v.basalt_weg = v.basalt_weg + v.basalt_mehr * query.delta_time * 20.0;"};
        size_t wo = i;
        for (auto* d : dazu) vorher.insert(vorher.begin() + static_cast<std::ptrdiff_t>(wo++), json::Wert(d));
        for (auto* d : {"v.basalt_tempo = 0.0;", "v.basalt_mehr = 0.0;", "v.basalt_weg = 0.0;"}) anfang.push_back(json::Wert(d));
        CreateDirectoryW((pack + L"\\entity").c_str(), nullptr);
        return dateien::jsonSchreiben(pack + kBeinDatei, neueste);
    }
    return false;  // Minecraft rechnet anders als erwartet
}
void beine(const std::wstring& pack, bool an) {
    const std::wstring merker = pack + L"\\beine.txt";
    const std::string soll = "1 " + dateien::kennung(dateien::modulPfad(nullptr));
    std::string ist, grund;
    if (an && dateien::gibtEs(pack + kBeinDatei) && dateien::lesen(merker, ist) && ist == soll) return;
    auto weg = [&] { DeleteFileW(merker.c_str()); DeleteFileW((pack + kBeinDatei).c_str()); };
    weg();
    if (!an) return;
    bool gut = false;
    if (!teile::geschuetzt([&] { gut = beineBauen(pack); }, grund)) gut = false;
    if (gut) gut = dateien::schreiben(merker, soll);
    if (!gut) weg();
    dateien::log(dateien::datenOrdner(), gut ? "Beine beim Springen: Spieler-Datei ins Pack gelegt" : "Beine beim Springen: Datei nicht erzeugt " + grund);
}

DWORD WINAPI faden(void*) {
    auto& l = lager();
    std::string grund;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const bool ok = teile::geschuetzt([] {
        if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_wic)))) throw std::exception("no image reader");
        verzeichnis();
        if (g_orte.empty()) throw std::exception("no item pictures in the game folder");
    }, grund);
    { std::lock_guard s(l.sperre); l.fehler = grund; }
    for (;;) {
        std::string n;
        std::wstring pack, klarPack, beinPack;
        bool schwung = false, tief = false, wasser = false, lava = false;
        { std::lock_guard s(l.sperre); pack.swap(l.feuerPack); klarPack.swap(l.klarPack); beinPack.swap(l.beinPack); schwung = l.beine; tief = l.feuerTief; wasser = l.wasser; lava = l.lava; }
        if (!pack.empty()) feuer(pack, tief);
        if (!klarPack.empty()) klar(klarPack, wasser, lava);
        if (!beinPack.empty()) beine(beinPack, schwung);
        { std::lock_guard s(l.sperre); if (!l.offen.empty()) { n = l.offen.front(); l.offen.pop_front(); } }
        if (n.empty()) { WaitForSingleObject(l.da, INFINITE); continue; }
        Kachel k;
        bool gut = false;
        Textur roh;
        if (ok && !teile::geschuetzt([&] {
            if (n[0] != '=') { gut = baue(n, k.p); return; }
            Bild b;
            if (lade(n.substr(1), b, true)) { roh = {b.b, b.h, std::move(b.p)}; gut = true; }
        }, grund)) gut = false;
        k.stand = gut ? Stand::Da : Stand::Fehlt;
        std::lock_guard s(l.sperre);
        if (n[0] == '=') l.texturen[n] = {k.stand, std::move(roh)};
        else l.kacheln[n] = std::move(k);
    }
}
}  // namespace

static void starte(Lager& l) {
    if (l.laeuft) return;
    l.laeuft = true;
    if (HANDLE h = CreateThread(nullptr, 0, faden, nullptr, 0, nullptr)) CloseHandle(h);
}
void niedrigesFeuer(const std::wstring& pack, bool an) {
    auto& l = lager();
    std::lock_guard s(l.sperre);
    if (pack.empty() || (!an && !l.laeuft && !dateien::gibtEs(feuerDatei(pack, kFeuer[0])))) return;  // nichts zu tun
    l.feuerPack = pack; l.feuerTief = an;
    starte(l);
    SetEvent(l.da);
}
void klareSicht(const std::wstring& pack, bool wasser, bool lava) {
    auto& l = lager();
    std::lock_guard s(l.sperre);
    if (pack.empty() || (!wasser && !lava && !l.laeuft && !dateien::gibtEs(pack + L"\\klar.txt"))) return;  // nichts zu tun
    l.klarPack = pack; l.wasser = wasser; l.lava = lava;
    starte(l);
    SetEvent(l.da);
}
void beinschwung(const std::wstring& pack, bool an) {
    auto& l = lager();
    std::lock_guard s(l.sperre);
    if (pack.empty() || (!an && !l.laeuft && !dateien::gibtEs(pack + L"\\beine.txt"))) return;  // nichts zu tun
    l.beinPack = pack; l.beine = an;
    starte(l);
    SetEvent(l.da);
}
Stand textur(const std::string& pfad, Textur& aus) {
    auto& l = lager();
    std::lock_guard s(l.sperre);
    starte(l);
    auto [t, neu] = l.texturen.try_emplace("=" + pfad, Stand::Wartet, Textur{});
    if (neu) { l.offen.push_back("=" + pfad); SetEvent(l.da); }
    if (t->second.first == Stand::Da) aus = t->second.second;
    return t->second.first;
}
Stand holen(const std::string& name, std::uint32_t* aus) {
    auto& l = lager();
    std::lock_guard s(l.sperre);
    starte(l);
    const auto [k, neu] = l.kacheln.try_emplace(name);
    if (neu) { l.offen.push_back(name); SetEvent(l.da); }
    if (k->second.stand == Stand::Da) std::memcpy(aus, k->second.p.data(), sizeof *aus * kKante * kKante);
    return k->second.stand;
}
std::string diagnose() {
    auto& l = lager();
    std::lock_guard s(l.sperre);
    if (!l.laeuft) return "Itembilder: nicht gebraucht";
    size_t da = 0;
    std::string fehlt;
    for (auto& [n, k] : l.kacheln) { da += k.stand == Stand::Da; if (k.stand == Stand::Fehlt && fehlt.size() < 300) fehlt += " " + n; }
    return "Itembilder: " + std::to_string(da) + " geladen" + (fehlt.empty() ? "" : ", ohne Bild:" + fehlt) + (l.fehler.empty() ? "" : " (" + l.fehler + ")");
}

}  // namespace itembilder
