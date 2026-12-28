#include "skins.h"
#include <windows.h>
#include <shellapi.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>
#include "../gemeinsam/dateien.h"
#include "../gemeinsam/optionen.h"
#include "arbeit.h"

namespace fs = std::filesystem;
using Microsoft::WRL::ComPtr;

namespace skins {
namespace {

const std::string kSelbst = "aaaaaaaa-7b21-4637-9b63-8ad63622ef01", kVanilla = "c18e65aa-7b21-4637-9b63-8ad63622ef01";
constexpr const char* kZeile = "game_skintypefull";

[[noreturn]] void fehler(const std::string& s) { throw std::runtime_error(s); }
fs::path ordner() { return fs::path(arbeit::datenOrdner()) / L"skins"; }
std::vector<fs::path> unterordner() {
    std::vector<fs::path> r;
    std::error_code e;
    for (auto& d : fs::directory_iterator(ordner(), e)) { std::error_code f; if (d.is_directory(f)) r.push_back(d.path()); }
    std::sort(r.begin(), r.end(), [](const fs::path& a, const fs::path& b) { return _wcsicmp(a.c_str(), b.c_str()) < 0; });
    return r;
}
fs::path datei(const std::string& name) {  // egal in welchem Ordner. Gibt es ihn nicht: ganz oben
    const std::wstring n = neustart::breit(name) + L".png";
    for (auto& o : unterordner()) if (dateien::gibtEs((o / n).wstring())) return o / n;
    return ordner() / n;
}
std::string sauber(const std::wstring& stamm) {  // steht in Minecrafts Einstellungen, deshalb nur einfache Zeichen
    std::string n;
    for (char c : neustart::utf8(stamm)) if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) n += c; else if (!n.empty() && n.back() != ' ') n += ' ';
    if (n.size() > 16) n.resize(16);
    while (!n.empty() && n.back() == ' ') n.pop_back();
    return n.empty() ? "Skin" : n;
}
std::string frei(const std::string& stamm) {
    std::string n = stamm;
    for (int i = 2; dateien::gibtEs(datei(n).wstring()); ++i) n = stamm + " " + std::to_string(i);
    return n;
}
void schreibe(const fs::path& p, const std::string& s) { if (!dateien::schreiben(p.wstring(), s)) fehler("Could not write " + neustart::utf8(p.filename().wstring()) + " (error " + std::to_string(GetLastError()) + ")."); }

Bild bildLesen(const fs::path& p) {
    struct Com { HRESULT r = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); ~Com() { if (SUCCEEDED(r)) CoUninitialize(); } } com;
    ComPtr<IWICImagingFactory> w;
    ComPtr<IWICBitmapDecoder> d;
    ComPtr<IWICBitmapFrameDecode> f;
    ComPtr<IWICFormatConverter> k;
    Bild b;
    UINT x = 0, y = 0;
    GUID art{};
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&w))) || FAILED(w->CreateDecoderFromFilename(p.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) ||
        FAILED(d->GetContainerFormat(&art)) || art != GUID_ContainerFormatPng || FAILED(d->GetFrame(0, &f)) || FAILED(f->GetSize(&x, &y)) || !x || !y || x > 128 || y > 128 || FAILED(w->CreateFormatConverter(&k)) ||
        FAILED(k->Initialize(f.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return b;
    b.p.resize(static_cast<size_t>(x) * y);
    if (FAILED(k->CopyPixels(nullptr, x * 4, static_cast<UINT>(b.p.size() * 4), reinterpret_cast<BYTE*>(b.p.data())))) return {};
    b.b = static_cast<int>(x); b.h = static_cast<int>(y);
    return b;
}
bool passt(const Bild& b) { return (b.b == 64 && (b.h == 64 || b.h == 32)) || (b.b == 128 && b.h == 128); }
bool duenn(const Bild& b) {  // bei dünnen Armen bleibt ein Streifen im Bild leer
    if (b.h < b.b) return false;
    const int m = b.b / 64;
    for (int y = 20; y < 32; ++y) if (b.p[static_cast<size_t>(y * m) * static_cast<size_t>(b.b) + static_cast<size_t>(54 * m)] >> 24) return false;
    return true;
}
std::string wert(const std::string& s) {
    std::string r;
    neustart::zeilen(s, [&](const std::string& k, size_t a, size_t n) { if (k == kZeile) r = s.substr(a, n); });
    return r;
}
std::string optionenText() { std::string s; const fs::path p = arbeit::optionen(); if (!p.empty()) dateien::lesen(p.wstring(), s); return s; }

// Die Bilddatei des Skins, den man in Minecraft selbst geladen und ausgewählt hat. Leer, wenn dort etwas anderes gewählt ist
fs::path spielDatei() {
    const std::string w = wert(optionenText());
    if (!w.starts_with(kSelbst + "_")) return {};
    const std::string id = w.substr(kSelbst.size() + 1);
    if (id.empty() || id.find_first_not_of("0123456789abcdefABCDEF-") != std::string::npos) return {};
    const fs::path p = fs::path(arbeit::optionen()).parent_path().parent_path() / L"custom_skins" / neustart::breit(id + ".png");
    return dateien::gibtEs(p.wstring()) ? p : fs::path();
}
fs::path vorher() { return fs::path(arbeit::datenOrdner()) / L"skin-vorher.png"; }  // was dort lag, bevor der Launcher etwas eintrug
std::string inhalt(const fs::path& p) { std::string s; dateien::lesen(p.wstring(), s); return s; }
std::string getragen(const std::string& bild) {  // welcher unserer Skins ist das?
    if (bild.empty()) return "";
    std::vector<fs::path> orte = unterordner();
    orte.push_back(ordner());
    std::error_code e;
    for (auto& o : orte) for (auto& d : fs::directory_iterator(o, e)) if (!_wcsicmp(d.path().extension().c_str(), L".png") && inhalt(d.path()) == bild) return neustart::utf8(d.path().stem().wstring());
    return "";
}
void altesPackWeg() { std::error_code e; fs::remove_all(arbeit::skinPack(), e); }  // bis 28.12.2026 ein Skin-Pack, Minecraft nahm die Auswahl daraus nicht an
std::vector<Skin> eigene() {
    std::vector<Skin> r;
    std::error_code e;
    auto orte = unterordner();
    orte.insert(orte.begin(), ordner());
    std::vector<std::pair<fs::path, std::wstring>> bilder;
    for (auto& o : orte) for (auto& d : fs::directory_iterator(o, e)) if (!_wcsicmp(d.path().extension().c_str(), L".png")) bilder.emplace_back(d.path(), o == ordner() ? L"" : o.filename().wstring());
    std::vector<std::string> namen;
    for (auto& [p, o] : bilder) {
        Skin q{neustart::utf8(p.stem().wstring()), false, bildLesen(p), o};
        if (!passt(q.bild)) continue;
        // Im Explorer hineingelegt: Name, den Minecraft nicht nimmt oder den es schon gibt
        const auto gleich = [&](const std::string& n) { return !_stricmp(n.c_str(), q.name.c_str()); };
        if (const std::string gut = sauber(p.stem().wstring()); (gut != q.name && !q.name.starts_with(gut + " ")) || std::any_of(namen.begin(), namen.end(), gleich)) {
            const std::string neu = frei(gut);
            if (!MoveFileW(p.c_str(), (p.parent_path() / (neustart::breit(neu) + L".png")).c_str())) continue;
            q.name = neu;
        }
        namen.push_back(q.name);
        q.schmal = duenn(q.bild);
        r.push_back(std::move(q));
    }
    std::sort(r.begin(), r.end(), [](const Skin& a, const Skin& b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
    return r;
}

// ---------- Figur ----------
struct V { float x, y, z; };
struct Maler {
    std::uint32_t* aus; int b, h; float cd, sd, cn, sn, mal; const Bild& t;
    std::vector<float> tiefe;
    float kd = 0, kn = 0;  // Drehung und Neigung nur für den Kopf
    V dreh(V p) const {
        if (kd != 0 || kn != 0) { const float y = std::cos(kn) * p.y - std::sin(kn) * p.z, z = std::sin(kn) * p.y + std::cos(kn) * p.z; p = {std::cos(kd) * p.x + std::sin(kd) * z, y, std::cos(kd) * z - std::sin(kd) * p.x}; }
        const float x = cd * p.x + sd * p.z, z = cd * p.z - sd * p.x; return {x, cn * p.y - sn * z, sn * p.y + cn * z};  // z zum Betrachter
    }
    void flaeche(V ecke, V eu, V ev, float tu, float tv, float tb, float th, V n) {
        const float hals = kd != 0 || kn != 0 ? 24.f : 16.f;  // der Kopf dreht sich um den Hals
        V o = dreh({ecke.x, ecke.y - hals, ecke.z});
        if (hals > 16) { o.y += cn * 8; o.z += sn * 8; }
        const V u = dreh(eu), v = dreh(ev), no = dreh(n);
        const float hell = .60f + .40f * std::abs(no.x * -.3f + no.y * .55f + no.z * .78f), m = static_cast<float>(t.b) / 64;
        const float ox = static_cast<float>(b) / 2 + o.x * mal, oy = static_cast<float>(h) / 2 - o.y * mal, ux = u.x * mal, uy = -u.y * mal, vx = v.x * mal, vy = -v.y * mal, det = ux * vy - uy * vx;
        if (std::abs(det) < 1e-3f) return;
        const int x0 = std::max(0, static_cast<int>(std::floor(ox + std::min({0.f, ux, vx, ux + vx})))), x1 = std::min(b - 1, static_cast<int>(std::ceil(ox + std::max({0.f, ux, vx, ux + vx}))));
        const int y0 = std::max(0, static_cast<int>(std::floor(oy + std::min({0.f, uy, vy, uy + vy})))), y1 = std::min(h - 1, static_cast<int>(std::ceil(oy + std::max({0.f, uy, vy, uy + vy}))));
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const float dx = static_cast<float>(x) + .5f - ox, dy = static_cast<float>(y) + .5f - oy, s = (dx * vy - dy * vx) / det, r = (dy * ux - dx * uy) / det;
            if (s < 0 || r < 0 || s >= 1 || r >= 1) continue;
            const float z = o.z + s * u.z + r * v.z;
            const size_t i = static_cast<size_t>(y) * static_cast<size_t>(b) + static_cast<size_t>(x);
            if (z <= tiefe[i]) continue;
            const int px = std::clamp(static_cast<int>((tu + s * tb) * m), 0, t.b - 1), py = std::clamp(static_cast<int>((tv + r * th) * m), 0, t.h - 1);
            const std::uint32_t c = t.p[static_cast<size_t>(py) * static_cast<size_t>(t.b) + static_cast<size_t>(px)];
            if (c >> 24 < 128) continue;
            tiefe[i] = z;
            auto ton = [&](int sh) { return static_cast<std::uint32_t>(static_cast<float>(c >> sh & 255) * hell) << sh; };
            aus[i] = 0xFF000000u | ton(0) | ton(8) | ton(16);
        }
    }
    // Kasten wie in Minecrafts Modellen: w x h x d, Bild ab (tu, tv), ringsum um dick größer. spiegel = alte Skins haben nur einen Arm und ein Bein
    void kasten(V a, float w, float hoch, float d, float dick, float tu, float tv, bool spiegel) {
        const float x0 = a.x - dick, x1 = a.x + w + dick, y0 = a.y - dick, y1 = a.y + hoch + dick, z0 = a.z - dick, z1 = a.z + d + dick, W = x1 - x0, H = y1 - y0, D = z1 - z0;
        struct F { V o, u, v; float tu, tv, tb, th; V n; } f[6]{{{x0, y1, z1}, {W, 0, 0}, {0, -H, 0}, tu + d, tv + d, w, hoch, {0, 0, 1}}, {{x1, y1, z0}, {-W, 0, 0}, {0, -H, 0}, tu + 2 * d + w, tv + d, w, hoch, {0, 0, -1}},
            {{x0, y1, z0}, {0, 0, D}, {0, -H, 0}, tu, tv + d, d, hoch, {-1, 0, 0}}, {{x1, y1, z1}, {0, 0, -D}, {0, -H, 0}, tu + d + w, tv + d, d, hoch, {1, 0, 0}},
            {{x0, y1, z0}, {W, 0, 0}, {0, 0, D}, tu + d, tv, w, d, {0, 1, 0}}, {{x0, y0, z0}, {W, 0, 0}, {0, 0, D}, tu + d + w, tv, w, d, {0, -1, 0}}};
        if (spiegel) { std::swap(f[2].tu, f[3].tu); for (auto& q : f) { q.tu += q.tb - 1e-3f; q.tb = -q.tb; } }
        for (auto& q : f) flaeche(q.o, q.u, q.v, q.tu, q.tv, q.tb, q.th, q.n);
    }
};
}  // namespace

Stand lesen(const std::wstring& spiel) {
    Stand s;
    s.alle = eigene();
    for (auto& o : unterordner()) s.ordner.push_back(o.filename().wstring());
    const std::string jetzt = wert(optionenText());
    std::string vanilla = "Steve";
    if (const fs::path p = spielDatei(); !p.empty()) {
        s.bereit = true;
        s.an = getragen(inhalt(p));
        s.minecraft.bild = bildLesen(s.an.empty() ? p : vorher());
        if (!passt(s.minecraft.bild)) s.minecraft.bild = {}; else s.minecraft.schmal = duenn(s.minecraft.bild);
        return s;
    }
    if (jetzt.starts_with(kVanilla + "_")) vanilla = jetzt.substr(kVanilla.size() + 1);
    else s.eigen = !jetzt.empty();
    if (spiel.empty()) return s;
    const fs::path o = fs::path(spiel) / L"data" / L"skin_packs" / L"vanilla";
    json::Wert w;
    std::string bild = "steve.png";
    if (dateien::jsonLesen((o / L"skins.json").wstring(), w)) if (const json::Wert* l = w.finde("skins")) for (auto& q : l->liste) if (q.text("localization_name") == vanilla) { bild = q.text("texture", bild); s.minecraft.schmal = q.text("geometry").ends_with("Slim"); }
    if (bild.find_first_of("/\\:") != std::string::npos) bild = "steve.png";
    s.minecraft.bild = bildLesen(o / neustart::breit(bild));
    if (!passt(s.minecraft.bild)) s.minecraft.bild = {};
    return s;
}
std::wstring ort(const std::wstring& o) {
    const fs::path p = o.empty() ? ordner() : ordner() / o;
    std::error_code e;
    fs::create_directories(p, e);
    if (e) fehler("The folder could not be created (error " + std::to_string(e.value()) + ").");
    return p.wstring();
}
std::string hinzu(const std::wstring& quelle, const std::wstring& ordnerName) {
    std::error_code ob;
    if (fs::is_directory(quelle, ob)) {
        std::string erster;
        int zahl = 0;
        for (auto& d : fs::directory_iterator(quelle, ob)) if (zahl < 200 && !_wcsicmp(d.path().extension().c_str(), L".png") && passt(bildLesen(d.path()))) { const std::string n = hinzu(d.path().wstring(), fs::path(quelle).filename().wstring()); if (!zahl++) erster = n; }
        if (!zahl) fehler("There are no skins in this folder.");
        return erster;
    }
    const Bild b = bildLesen(quelle);
    if (!b.b) fehler("This is not a skin. Choose a PNG picture with 64 x 64 pixels.");
    if (!passt(b)) fehler("This picture is " + std::to_string(b.b) + " x " + std::to_string(b.h) + ". A skin has 64 x 64 or 128 x 128 pixels.");
    const fs::path o = ort(ordnerName);
    const std::string n = frei(sauber(fs::path(quelle).stem().wstring()));
    if (!CopyFileW(quelle.c_str(), (o / (neustart::breit(n) + L".png")).c_str(), TRUE)) fehler("The skin could not be copied (error " + std::to_string(GetLastError()) + ").");
    return n;
}
void entfernen(const std::string& name) {
    if (const fs::path p = spielDatei(); !p.empty() && inhalt(p) == inhalt(datei(name)) && dateien::gibtEs(vorher().wstring())) tragen("");
    const std::wstring p = datei(name).wstring();
    if (!dateien::umgebung(L"BC_DATEN").empty()) DeleteFileW(p.c_str());
    else {
        std::wstring von = p + L'\0';
        SHFILEOPSTRUCTW o{nullptr, FO_DELETE, von.c_str(), nullptr, FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI, FALSE, nullptr, nullptr};
        if (SHFileOperationW(&o) || o.fAnyOperationsAborted) fehler("The skin could not be moved to the recycle bin.");
    }
}
void tragen(const std::string& name) {
    arbeit::mussZuSein();
    altesPackWeg();
    const fs::path ziel = spielDatei();
    if (ziel.empty()) fehler("Load any skin once in Minecraft first, then close Minecraft.");
    const std::string jetzt = inhalt(ziel);
    if (name.empty()) {
        if (getragen(jetzt).empty()) return;
        if (!dateien::gibtEs(vorher().wstring())) fehler("Your old skin is not known. Choose another one in Minecraft.");
        schreibe(ziel, inhalt(vorher()));
        return;
    }
    const std::string neu = inhalt(datei(name));
    if (neu.empty()) fehler("This skin is no longer there.");
    if (getragen(jetzt).empty()) schreibe(vorher(), jetzt);
    schreibe(ziel, neu);
}
void aufraeumen() {
    altesPackWeg();
    if (!spielDatei().empty() && dateien::gibtEs(vorher().wstring())) tragen("");
}

void malen(const Skin& s, float drehung, float neigung, float kopfDrehung, float kopfNeigung, float mal, std::uint32_t* aus, int b, int h) {
    std::fill_n(aus, static_cast<size_t>(b) * static_cast<size_t>(h), 0u);
    if (s.bild.p.empty()) return;
    Maler m{aus, b, h, std::cos(drehung), std::sin(drehung), std::cos(neigung), std::sin(neigung), mal, s.bild, std::vector<float>(static_cast<size_t>(b) * static_cast<size_t>(h), -1e9f)};
    const bool alt = s.bild.h < s.bild.b;
    const float arm = s.schmal ? 3.f : 4.f;
    m.kd = kopfDrehung - drehung * .6f; m.kn = kopfNeigung;
    if (m.kd == 0) m.kd = 1e-4f;
    m.kasten({-4, 24, -4}, 8, 8, 8, 0, 0, 0, false);
    m.kasten({-4, 24, -4}, 8, 8, 8, .5f, 32, 0, false);  // zweite Schicht
    m.kd = m.kn = 0;
    m.kasten({-4, 12, -2}, 8, 12, 4, 0, 16, 16, false);
    m.kasten({-4 - arm, 12, -2}, arm, 12, 4, 0, 40, 16, false);
    m.kasten({-4, 0, -2}, 4, 12, 4, 0, 0, 16, false);
    m.kasten({4, 12, -2}, arm, 12, 4, 0, alt ? 40.f : 32.f, alt ? 16.f : 48.f, alt);
    m.kasten({0, 0, -2}, 4, 12, 4, 0, alt ? 0.f : 16.f, alt ? 16.f : 48.f, alt);
    if (alt) return;
    m.kasten({-4, 12, -2}, 8, 12, 4, .25f, 16, 32, false);
    m.kasten({-4 - arm, 12, -2}, arm, 12, 4, .24f, 40, 32, false);
    m.kasten({-4, 0, -2}, 4, 12, 4, .24f, 0, 32, false);
    m.kasten({4, 12, -2}, arm, 12, 4, .24f, 48, 48, false);
    m.kasten({0, 0, -2}, 4, 12, 4, .23f, 0, 48, false);
}
Bild kopf(const Skin& s) {
    Bild k;
    if (s.bild.p.empty()) return k;
    k.b = k.h = 8; k.p.resize(64);
    const int m = s.bild.b / 64;
    auto bei = [&](int x, int y) { return s.bild.p[static_cast<size_t>(y * m) * static_cast<size_t>(s.bild.b) + static_cast<size_t>(x * m)]; };
    for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) { const auto hut = bei(40 + x, 8 + y); k.p[static_cast<size_t>(y * 8 + x)] = (hut >> 24 > 127 ? hut : bei(8 + x, 8 + y)) | 0xFF000000u; }
    return k;
}

}  // namespace skins
