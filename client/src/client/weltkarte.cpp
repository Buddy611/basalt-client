#include "weltkarte.h"
#include <windows.h>
#include <compressapi.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "../gemeinsam/dateien.h"
#include "packs.h"
#include "teile.h"

namespace weltkarte {
namespace {
constexpr int kKante = 512;  // Blöcke je Datei und Richtung
constexpr size_t kBytes = static_cast<size_t>(kKante) * kKante * 2;
struct Gebiet { std::vector<std::uint16_t> p; bool neu = false, gelesen = false; ULONGLONG zeit = 0; };
struct Weg { std::wstring ordner; long long nr; Gebiet g; };
std::mutex g_sperre;
std::unordered_map<long long, Gebiet> g_gebiete;
std::unordered_set<long long> g_bestellt, g_leer;
std::vector<Weg> g_weg;                // noch zu speichern, gehört zu einer schon verlassenen Welt
std::wstring g_ordner;                 // leer = noch nicht bekannt, zu welcher Welt die Karte gehört
std::string g_welt, g_fehler;
int g_dimension = -1, g_realm = -1;
unsigned g_sitzung = 0, g_gefragt = 0;
ULONGLONG g_letzter = 0;
std::atomic<unsigned> g_stand{1};
std::atomic<bool> g_an{false};
std::atomic<int> g_gespeichert{0}, g_geladen{0};
HANDLE g_da = nullptr;

long long nummer(int x, int z) { return static_cast<long long>((static_cast<unsigned long long>(static_cast<unsigned>(x)) << 32) | static_cast<unsigned>(z)); }
std::wstring datei(const std::wstring& ordner, long long k) { return ordner + L"\\" + std::to_wstring(static_cast<int>(k >> 32)) + L"." + std::to_wstring(static_cast<int>(static_cast<unsigned>(k))) + L".karte"; }

// Auf Platte: „BKM1“ und der gepackte Inhalt
bool laden(const std::wstring& p, std::vector<std::uint16_t>& aus) {
    std::string s;
    if (!dateien::lesen(p, s) || s.size() < 8 || s.compare(0, 4, "BKM1")) return false;
    DECOMPRESSOR_HANDLE h = nullptr;
    if (!CreateDecompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, nullptr, &h)) return false;
    aus.assign(kBytes / 2, 0);
    SIZE_T n = 0;
    const bool ok = Decompress(h, s.data() + 4, s.size() - 4, aus.data(), kBytes, &n) && n == kBytes;
    CloseDecompressor(h);
    return ok;
}
bool speichern(const std::wstring& p, const std::vector<std::uint16_t>& was) {
    COMPRESSOR_HANDLE h = nullptr;
    if (!CreateCompressor(COMPRESS_ALGORITHM_XPRESS_HUFF, nullptr, &h)) return false;
    std::string s(kBytes + 4096, '\0');
    SIZE_T n = 0;
    const bool ok = Compress(h, was.data(), kBytes, s.data() + 4, s.size() - 4, &n) != 0;
    CloseCompressor(h);
    if (!ok) return false;
    std::memcpy(s.data(), "BKM1", 4);
    s.resize(n + 4);
    return dateien::schreiben(p, s);
}
void auffuellen(std::vector<std::uint16_t>& neu, const std::vector<std::uint16_t>& alt) {
    if (neu.empty()) { neu = alt; return; }
    for (size_t i = 0; i < neu.size(); ++i) if (!neu[i]) neu[i] = alt[i];
}
void sichern(Weg& w) {
    const std::wstring p = datei(w.ordner, w.nr);
    if (!w.g.gelesen) if (std::vector<std::uint16_t> alt; laden(p, alt)) auffuellen(w.g.p, alt);
    if (!speichern(p, w.g.p)) throw std::runtime_error("the map could not be saved");
    ++g_gespeichert;
}
// Eigene Welten unterscheidet der Ordner, alles andere der Name
std::wstring ordnerFuer(const std::string& welt, int dimension, int realm) {
    std::wstring eigen;
    const bool hier = packs::eigeneWelt(&eigen);
    unsigned long long h = 0xCBF29CE484222325u;
    auto dazu = [&](const void* p, size_t n) { for (size_t i = 0; i < n; ++i) h = (h ^ static_cast<const unsigned char*>(p)[i]) * 0x100000001B3u; };
    if (hier) dazu(eigen.data(), eigen.size() * 2); else dazu(welt.data(), welt.size());
    wchar_t n[40];
    swprintf_s(n, L"%s-%016llx", hier ? L"welt" : realm == 1 ? L"realm" : L"server", h);
    std::wstring o = dateien::datenOrdner() + L"\\karten";
    CreateDirectoryW(o.c_str(), nullptr);
    o += std::wstring(L"\\") + n;
    if (CreateDirectoryW(o.c_str(), nullptr)) dateien::schreiben(o + L"\\name.txt", welt + "\n");
    o += L"\\" + std::to_wstring(dimension);
    CreateDirectoryW(o.c_str(), nullptr);
    return o;
}
void runde(ULONGLONG& zuletzt) {
    std::string welt; int dimension = 0, realm = 0; unsigned sitzung = 0; bool fragen = false;
    { std::lock_guard s(g_sperre); if (g_gefragt != g_sitzung) { fragen = true; welt = g_welt; dimension = g_dimension; realm = g_realm; sitzung = g_gefragt = g_sitzung; } }
    if (fragen) {
        const std::wstring o = ordnerFuer(welt, dimension, realm);
        std::lock_guard s(g_sperre);
        if (sitzung == g_sitzung) { g_ordner = o; for (auto& [k, g] : g_gebiete) if (!g.gelesen) g_bestellt.insert(k); }
    }
    std::vector<Weg> weg;
    const ULONGLONG jetzt = GetTickCount64();
    {
        std::lock_guard s(g_sperre);
        weg.swap(g_weg);
        if (!g_ordner.empty() && jetzt - zuletzt > 15000) {
            zuletzt = jetzt;
            for (auto& [k, g] : g_gebiete) if (g.neu) { g.neu = false; weg.push_back({g_ordner, k, g}); }
        }
    }
    for (auto& w : weg) sichern(w);
    for (;;) {
        long long k = 0; std::wstring o;
        {
            std::lock_guard s(g_sperre);
            if (g_ordner.empty() || g_bestellt.empty()) break;
            k = *g_bestellt.begin(); g_bestellt.erase(g_bestellt.begin()); o = g_ordner; sitzung = g_sitzung;
        }
        std::vector<std::uint16_t> alt;
        const bool da = laden(datei(o, k), alt);
        std::lock_guard s(g_sperre);
        if (sitzung != g_sitzung) continue;
        const auto g = g_gebiete.find(k);
        if (!da) { if (g == g_gebiete.end()) g_leer.insert(k); else g->second.gelesen = true; continue; }
        auto& ziel = g_gebiete[k];
        auffuellen(ziel.p, alt);
        ziel.gelesen = true; ziel.zeit = GetTickCount64();
        ++g_geladen; ++g_stand;
    }
    std::lock_guard s(g_sperre);
    while (g_gebiete.size() > 90) {  // lange nicht gesehen: aus dem Speicher, auf der Platte bleibt es
        auto alt = g_gebiete.end();
        for (auto i = g_gebiete.begin(); i != g_gebiete.end(); ++i) if (!i->second.neu && (alt == g_gebiete.end() || i->second.zeit < alt->second.zeit)) alt = i;
        if (alt == g_gebiete.end()) break;
        g_gebiete.erase(alt);
    }
}
DWORD WINAPI faden(void*) {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    ULONGLONG zuletzt = GetTickCount64();
    std::string grund;
    while (teile::geschuetzt([&] { runde(zuletzt); }, grund)) WaitForSingleObject(g_da, 1000);
    dateien::log(dateien::datenOrdner(), "Weltkarte: " + grund);
    std::lock_guard s(g_sperre);
    g_fehler = grund;
    return 0;
}
}  // namespace

void an(bool ja) {
    if (g_an.exchange(ja) == ja || !ja) return;
    std::lock_guard s(g_sperre);
    if (g_da && g_fehler.empty()) return;
    g_fehler.clear();
    if (!g_da) g_da = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (HANDLE h = CreateThread(nullptr, 0, faden, nullptr, 0, nullptr)) CloseHandle(h);
}
bool ort(const std::string& welt, int dimension, int realm) {
    const ULONGLONG jetzt = GetTickCount64();
    std::lock_guard s(g_sperre);
    // Gleicher Name heißt nicht gleiche Welt: Wer neu beitritt, war vorher kurz in keiner
    const bool neu = welt != g_welt || dimension != g_dimension || realm != g_realm || jetzt - g_letzter > 1500;
    g_letzter = jetzt;
    if (!neu) return false;
    if (!g_ordner.empty()) for (auto& [k, g] : g_gebiete) if (g.neu) g_weg.push_back({g_ordner, k, std::move(g)});
    g_gebiete.clear(); g_bestellt.clear(); g_leer.clear(); g_ordner.clear();
    g_welt = welt; g_dimension = dimension; g_realm = realm;
    ++g_sitzung; ++g_stand;
    if (g_da) SetEvent(g_da);
    return true;
}
void stueck(int x, int z, const std::uint32_t* farbe) {
    if (!g_an) return;
    std::lock_guard s(g_sperre);
    const long long k = nummer(x >> 5, z >> 5);
    auto& g = g_gebiete[k];
    if (g.p.empty()) { g.p.assign(kBytes / 2, 0); g.zeit = GetTickCount64(); g_leer.erase(k); g_bestellt.insert(k); if (g_da) SetEvent(g_da); }
    bool neu = false;
    const size_t ab = static_cast<size_t>((z & 31) * 16) * kKante + static_cast<size_t>((x & 31) * 16);
    for (int i = 0; i < 256; ++i) {
        const std::uint32_t f = farbe[i];
        if (!f) continue;
        const auto w = std::max<std::uint16_t>(0x0020, static_cast<std::uint16_t>((f & 0xF8) << 8 | (f >> 5 & 0x7E0) | (f >> 19 & 0x1F)));
        auto& q = g.p[ab + static_cast<size_t>(i >> 4) * kKante + static_cast<size_t>(i & 15)];
        if (q != w) { q = w; neu = true; }
    }
    if (neu) { g.neu = true; ++g_stand; }
}
void bild(int x, int z, int n, std::uint32_t* aus) {
    std::lock_guard s(g_sperre);
    if (!g_fehler.empty()) throw std::runtime_error(g_fehler);
    std::memset(aus, 0, sizeof *aus * kB * kH);
    const ULONGLONG jetzt = GetTickCount64();
    // Das Raster hängt an der Welt, nicht am Ausschnitt: sonst flimmert die Karte beim Ziehen
    const int x0 = (static_cast<int>(std::floor(static_cast<double>(x) / n)) - kB / 2) * n, z0 = (static_cast<int>(std::floor(static_cast<double>(z) / n)) - kH / 2) * n;
    for (int gz = z0 >> 9; gz <= (z0 + (kH - 1) * n) >> 9; ++gz) for (int gx = x0 >> 9; gx <= (x0 + (kB - 1) * n) >> 9; ++gx) {
        const long long k = nummer(gx, gz);
        const auto g = g_gebiete.find(k);
        if (g == g_gebiete.end() || g->second.p.empty()) { if (!g_leer.contains(k) && g_bestellt.insert(k).second && g_da) SetEvent(g_da); continue; }
        g->second.zeit = jetzt;
        const std::uint16_t* p = g->second.p.data();
        const int von = std::max(0, (gx * kKante - x0 + n - 1) / n), bis = std::min(kB, (gx * kKante + kKante - x0 + n - 1) / n);
        for (int r = std::max(0, (gz * kKante - z0 + n - 1) / n), e = std::min(kH, (gz * kKante + kKante - z0 + n - 1) / n); r < e; ++r) {
            const std::uint16_t* zeile = p + static_cast<size_t>(z0 + r * n - gz * kKante) * kKante;
            std::uint32_t* ziel = aus + static_cast<size_t>(r) * kB;
            for (int c = von; c < bis; ++c) if (const std::uint32_t w = zeile[x0 + c * n - gx * kKante]) {
                const std::uint32_t rot = w >> 11, gr = w >> 5 & 63, bl = w & 31;
                ziel[c] = 0xFF000000u | (rot << 3 | rot >> 2) | (gr << 2 | gr >> 4) << 8 | (bl << 3 | bl >> 2) << 16;
            }
        }
    }
}
unsigned stand() { return g_stand; }
std::string diagnose() {
    std::lock_guard s(g_sperre);
    return "Weltkarte: " + std::to_string(g_gebiete.size()) + " Gebiete im Speicher, " + std::to_string(g_geladen.load()) + " geladen, " + std::to_string(g_gespeichert.load()) + " gespeichert" + (g_fehler.empty() ? "" : ", Fehler: " + g_fehler);
}
}  // namespace weltkarte
