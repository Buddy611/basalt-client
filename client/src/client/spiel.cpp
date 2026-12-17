#include "spiel.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include "shulker.h"
#include "signaturen.h"
#include "suche.h"
#include "welt.h"

namespace spiel {
namespace {
using namespace suche;

Wege wegeFinden(const Byte* basis, const Byte* sichtfeld) {
    Wege w{};
    auto suche = [&](const char* sig, size_t hoechstens) { return imCode(basis, sig, hoechstens); };
    auto feld = [](int v) { return v > 0 && v < 0x4000 && v % 8 == 0; };
    const auto k = sichtfeld ? treffer({sichtfeld, sichtfeld + 0x60}, muster(signaturen::kKlient)) : std::vector<const Byte*>{};
    const auto s = suche(signaturen::kSpieler, 2), q = suche(signaturen::kKoerper, 2);
    if (k.size() != 1 || s.size() != 1 || q.size() != 1) { w.fehler = "player position not found in this Minecraft version"; return w; }
    w.klient = k[0][signaturen::kKlientFeld];
    w.spieler = zahl(s[0] + signaturen::kSpielerPlatz);
    w.drehung = zahl(s[0] + signaturen::kSpielerDrehung);
    w.koerper = zahl(q[0] + signaturen::kKoerperFeld);
    if (!feld(w.klient) || !feld(w.spieler) || !feld(w.drehung) || !feld(w.koerper)) { w.fehler = "player looks different in this Minecraft version"; return w; }
    const auto b = suche(signaturen::kWelt, 8), n = suche(signaturen::kBiomName, 2);
    w.biomFehler = "biome not found in this Minecraft version";
    if (b.empty() || n.size() != 1) return w;
    auto ziel = [](const Byte* p) { return p + signaturen::kWeltBiom + 4 + zahl(p + signaturen::kWeltBiom); };
    for (auto* p : b)
        if (zahl(p + signaturen::kWeltDimension) != zahl(b[0] + signaturen::kWeltDimension) || p[signaturen::kWeltPlatz] != b[0][signaturen::kWeltPlatz] || ziel(p) != ziel(b[0])) return w;
    w.dimension = zahl(b[0] + signaturen::kWeltDimension);
    w.welt = b[0][signaturen::kWeltPlatz];
    w.biomName = zahl(n[0] + signaturen::kBiomNameFeld);
    if (!feld(w.dimension) || !feld(w.welt) || !feld(w.biomName)) return w;
    w.biom = const_cast<Byte*>(ziel(b[0]));
    w.biomFehler.clear();
    return w;
}
bool gradPruefen(const Byte* p) {
    const Byte* a = p + signaturen::kSichtfeldGrad;
    float z;
    std::memcpy(&z, a + 4 + *reinterpret_cast<const int*>(a), sizeof z);
    return std::abs(z - 0.0174533f) < 1e-5f;
}

bool kreuzPruefen(const Byte* p) {
    const auto t = treffer({p, p + 0x300}, muster(signaturen::kKreuzLaden), 1);
    if (t.empty()) return false;
    const Byte* a = t[0] + 3;
    return !std::memcmp(a + 4 + zahl(a), signaturen::kKreuzBild, std::strlen(signaturen::kKreuzBild) + 1);
}

Funde g_funde;
using SichtfeldFn = float*(__fastcall*)(void*, float*);
using HelligkeitFn = float(__fastcall*)(void*);
SichtfeldFn g_sichtfeld;
HelligkeitFn g_helligkeit;
using KreuzFn = void(__fastcall*)(void*, void*, void*, void*, void*, void*);
KreuzFn g_kreuz;
using AnsichtFn = int(__fastcall*)(void*);
using FigurFn = void(__fastcall*)(void*, void*);  // zweite Angabe: Verweis auf das Spiel. Minecraft braucht sie erst eine Funktion tiefer
AnsichtFn g_ansicht;
FigurFn g_figur;
constexpr ULONGLONG kNachlauf = 450;  // nach Freelook dreht erst die Kamera zurück, dann darf die Figur ihr wieder folgen
std::atomic<ULONGLONG> g_frei{0};
std::atomic<int> g_ansichtEcht{0};
std::atomic<unsigned> g_fragenAnsicht{0}, g_fragenFigur{0};
std::atomic<ULONGLONG> g_kreuzWeg{0}, g_kreuzZeit{0};
std::atomic<unsigned> g_fragenKreuz{0};
std::atomic<float> g_zoom{1}, g_hell{0}, g_letztes{0};
std::atomic<ULONGLONG> g_zeit{0};
std::atomic<unsigned> g_fragenSicht{0}, g_fragenHell{0};

// ---------- Ort des Spielers ----------
std::atomic<bool> g_ortAn{false}, g_ortKaputt{false};
std::mutex g_ortSperre;
Ort g_ort;
ULONGLONG g_ortZeit = 0;
std::atomic<unsigned> g_orte{0};
std::atomic<ULONGLONG> g_ortFehler{0};  // Stelle des Fehlers, fürs Log
struct Roh { bool da; float koerper[6], drehung; char biom[64]; };

// Nur einfache Daten, damit __try erlaubt ist. nocf: die Biom-Funktion steht nicht in der Sprungliste des Spiels
__declspec(guard(nocf)) void ortRoh(void* kamera, const Wege& w, bool mitBiom, Roh& r) {
    void* klient = lesen<void*>(kamera, w.klient);
    void* spieler = klient ? ruf(klient, w.spieler) : nullptr;
    if (!spieler) return;
    const void *k = lesen<void*>(spieler, w.koerper), *d = lesen<void*>(spieler, w.drehung);
    if (!k || !d) return;
    std::memcpy(r.koerper, k, sizeof r.koerper);
    r.drehung = lesen<float>(d, 4);
    for (float v : r.koerper) if (!(std::abs(v) < 1e8f)) return;
    r.da = true;
    void* dimension = mitBiom && w.biom ? lesen<void*>(spieler, w.dimension) : nullptr;
    void* welt = dimension ? ruf(dimension, w.welt) : nullptr;
    if (!welt) return;
    const int ort[3]{static_cast<int>(std::floor((r.koerper[0] + r.koerper[3]) / 2)), static_cast<int>(std::floor(r.koerper[1] + .01f)), static_cast<int>(std::floor((r.koerper[2] + r.koerper[5]) / 2))};
    const void* biom = reinterpret_cast<const void*(__fastcall*)(void*, const int*)>(w.biom)(welt, ort);
    if (!biom) return;
    kennung(static_cast<const Byte*>(biom) + w.biomName, r.biom);
}
bool ortSicher(void* kamera, const Wege& w, bool mitBiom, Roh& r) {
    __try { ortRoh(kamera, w, mitBiom, r); return true; } __except (g_ortFehler = reinterpret_cast<ULONGLONG>(GetExceptionInformation()->ExceptionRecord->ExceptionAddress), EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void ortLesen(void* kamera) {
    if (!kamera || !g_ortAn || g_ortKaputt) return;
    static ULONGLONG biomZeit = 0, pause = 0;
    static int fehler = 0;
    const ULONGLONG jetzt = GetTickCount64();
    if (jetzt < pause) return;
    const bool mitBiom = jetzt - biomZeit >= 250;
    Roh r{};
    if (!ortSicher(kamera, g_funde.wege, mitBiom, r)) {  // kann beim Verlassen einer Welt einmal vorkommen, erst dreimal in Folge zählt
        pause = jetzt + 300;
        if (++fehler >= 3) { fehler = 0; g_ortKaputt = true; }
        return;
    }
    fehler = 0;
    if (!r.da) return;
    if (mitBiom) biomZeit = jetzt;
    ++g_orte;
    std::lock_guard s(g_ortSperre);
    g_ort.x = (r.koerper[0] + r.koerper[3]) / 2; g_ort.y = r.koerper[1]; g_ort.z = (r.koerper[2] + r.koerper[5]) / 2;
    g_ort.drehung = r.drehung;
    if (mitBiom) g_ort.biom = r.biom;
    g_ortZeit = jetzt;
}

float* __fastcall meinSichtfeld(void* selbst, float* aus) {
    float* r = g_sichtfeld(selbst, aus);
    ++g_fragenSicht;
    ortLesen(selbst);
    const float z = g_zoom;
    const bool da = *reinterpret_cast<const bool*>(aus + 1);
    if (da) g_letztes = *aus;
    if (da && z > 1.001f && *aus > .02f && *aus < 3.f && GetTickCount64() - g_zeit < 1000) *aus = 2 * std::atan(std::tan(*aus / 2) / z);
    if (da && *aus > .02f && *aus < 3.f) welt::abtasten(selbst, g_funde.wege, *aus);
    return r;
}
float __fastcall meineHelligkeit(void* selbst) {
    const float echt = g_helligkeit(selbst), neu = g_hell;
    ++g_fragenHell;
    return neu > 0 && echt >= 0 && echt <= 1 ? std::max(neu, echt) : echt;  // unerwarteter Wert: nichts ändern
}
void __fastcall meinKreuz(void* selbst, void* bild, void* klient, void* feld, void* e, void* f) {
    const ULONGLONG jetzt = GetTickCount64();
    ++g_fragenKreuz;
    g_kreuzZeit = jetzt;
    if (jetzt - g_kreuzWeg >= 500) g_kreuz(selbst, bild, klient, feld, e, f);
}
int __fastcall meineAnsicht(void* selbst) {
    const int echt = g_ansicht(selbst);
    ++g_fragenAnsicht;
    g_ansichtEcht = echt;
    return echt == 0 && GetTickCount64() - g_frei < 250 ? 1 : echt;
}
void __fastcall meineFigur(void* selbst, void* spiel) {
    ++g_fragenFigur;
    if (GetTickCount64() - g_frei >= kNachlauf) g_figur(selbst, spiel);
}

}  // namespace

Fund finde(const Byte* basis, const char* sig, size_t hoechstens, bool (*pruefe)(const Byte*)) {
    const auto* nt = kopf(basis);
    const auto* s = IMAGE_FIRST_SECTION(nt);
    const auto m = muster(sig);
    std::vector<const Byte*> t;
    std::vector<Bereich> daten;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++s) {
        const Bereich b{basis + s->VirtualAddress, basis + s->VirtualAddress + s->Misc.VirtualSize};
        if (s->Characteristics & IMAGE_SCN_MEM_EXECUTE) { auto n = treffer(b, m); t.insert(t.end(), n.begin(), n.end()); }
        else if ((s->Characteristics & IMAGE_SCN_CNT_INITIALIZED_DATA) && !(s->Characteristics & IMAGE_SCN_MEM_WRITE)) daten.push_back(b);
    }
    if (t.empty()) return {{}, "not found in this Minecraft version"};
    if (t.size() > 1) return {{}, "found more than once in this Minecraft version"};
    const Byte* f = anfang(basis, t[0]);
    if (!f || (pruefe && !pruefe(t[0]))) return {{}, "looks different in this Minecraft version"};
    Fund r;
    for (auto& b : daten)
        for (auto* p = reinterpret_cast<void* const*>(b.von); reinterpret_cast<const Byte*>(p + 1) <= b.bis; ++p)
            if (*p == f) r.plaetze.push_back(const_cast<void**>(p));
    r.fehler = r.plaetze.empty() || r.plaetze.size() > hoechstens ? "function table not found" : "";
    return r;
}

void einhaengen(const Fund& f, void* neu, void** alt) {
    if (*alt) return;  // bleibt eingehängt, ausgeschaltet reicht sie nur durch
    *alt = *f.plaetze[0];
    for (void** p : f.plaetze) {
        DWORD schutz;
        if (!VirtualProtect(p, sizeof *p, PAGE_READWRITE, &schutz)) throw std::exception("function table is locked");
        InterlockedExchangePointer(p, neu);
        VirtualProtect(p, sizeof *p, schutz, &schutz);
    }
}

Funde suchen(const unsigned char* basis) {
    Funde f{finde(basis, signaturen::kSichtfeld, 1, gradPruefen), finde(basis, signaturen::kHelligkeit, 4, nullptr), finde(basis, signaturen::kKreuz, 1, kreuzPruefen),
            finde(basis, signaturen::kAnsicht, 4, nullptr), finde(basis, signaturen::kFigur, 1, nullptr), {}};
    f.wege = wegeFinden(basis, f.sichtfeld.plaetze.empty() ? nullptr : static_cast<const Byte*>(*f.sichtfeld.plaetze[0]));
    welt::suchen(basis, f.wege.biom != nullptr);
    shulker::suchen(basis);
    return f;
}
void vorbereiten() { g_funde = suchen(reinterpret_cast<const Byte*>(GetModuleHandleW(nullptr))); }
bool sichtfeldDa(std::string& grund) { grund = g_funde.sichtfeld.fehler; return grund.empty(); }
bool helligkeitDa(std::string& grund) { grund = g_funde.helligkeit.fehler; return grund.empty(); }
bool kreuzDa(std::string& grund) { grund = g_funde.kreuz.fehler; return grund.empty(); }
bool freelookDa(std::string& grund) { return (grund = g_funde.ansicht.fehler).empty() && (grund = g_funde.figur.fehler).empty(); }
bool ortDa(std::string& grund) { return sichtfeldDa(grund) && (grund = g_funde.wege.fehler).empty(); }
bool biomDa() { return g_funde.wege.biom != nullptr; }
void ortEinhaengen() { g_ortKaputt = false; sichtfeldEinhaengen(); g_ortAn = true; }
bool ort(Ort& aus) {
    if (g_ortKaputt) {
        HMODULE m = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(g_ortFehler.load()), &m);
        char b[96];
        std::snprintf(b, sizeof b, "reading the player failed at %s+0x%llX", m == GetModuleHandleW(nullptr) ? "game" : "client", g_ortFehler - reinterpret_cast<ULONGLONG>(m));
        throw std::exception(b);
    }
    std::lock_guard s(g_ortSperre);
    if (!g_ortZeit || GetTickCount64() - g_ortZeit > 1000) return false;
    aus = g_ort;
    return true;
}
void sichtfeldEinhaengen() { einhaengen(g_funde.sichtfeld, reinterpret_cast<void*>(meinSichtfeld), reinterpret_cast<void**>(&g_sichtfeld)); }
void helligkeitEinhaengen() { einhaengen(g_funde.helligkeit, reinterpret_cast<void*>(meineHelligkeit), reinterpret_cast<void**>(&g_helligkeit)); }
void kreuzEinhaengen() { einhaengen(g_funde.kreuz, reinterpret_cast<void*>(meinKreuz), reinterpret_cast<void**>(&g_kreuz)); }
void freelookEinhaengen() {
    einhaengen(g_funde.ansicht, reinterpret_cast<void*>(meineAnsicht), reinterpret_cast<void**>(&g_ansicht));
    einhaengen(g_funde.figur, reinterpret_cast<void*>(meineFigur), reinterpret_cast<void**>(&g_figur));
}
void freelook(bool an) { if (an) g_frei = GetTickCount64(); }
int ansicht() { return g_ansichtEcht; }
bool freelookLaeuft() { return GetTickCount64() - g_frei < kNachlauf; }
void kreuzWeg(bool weg) { g_kreuzWeg = weg ? GetTickCount64() : 0; }
bool kreuzGefragt() { return GetTickCount64() - g_kreuzZeit < 250; }
void zoom(float f) { g_zeit = GetTickCount64(); g_zoom = f; }
void helligkeit(float w) { g_hell = w; }
std::string diagnose() {
    char b[320];
    std::snprintf(b, sizeof b, "Spiel: Sichtfeld %u-mal gefragt (zuletzt %.0f Grad), Helligkeit %u-mal, Fadenkreuz %u-mal, Ansicht %u-mal, Figur %u-mal, Ort %u-mal gelesen%s%s", g_fragenSicht.load(), g_letztes * 57.2958f, g_fragenHell.load(), g_fragenKreuz.load(), g_fragenAnsicht.load(), g_fragenFigur.load(), g_orte.load(),
                  g_ortKaputt ? " (abgebrochen)" : "", biomDa() ? "" : ", Biom nicht gefunden");
    return b;
}

}  // namespace spiel
