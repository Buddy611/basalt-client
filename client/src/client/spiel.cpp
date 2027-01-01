#include "spiel.h"
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <utility>
#include "itemtext.h"
#include "shulker.h"
#include "signaturen.h"
#include "suche.h"
#include "welt.h"
#include "weltrahmen.h"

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
AnsichtFn g_ansicht, g_rahmen;
std::atomic<ULONGLONG> g_rahmenAn{0};
std::atomic<bool> g_rahmenGewollt{true};
const void* g_rahmenStelle = nullptr;
FigurFn g_figur;
constexpr ULONGLONG kNachlauf = 450;  // nach Freelook dreht erst die Kamera zurück, dann darf die Figur ihr wieder folgen
std::atomic<ULONGLONG> g_frei{0};
std::atomic<int> g_ansichtEcht{0};
std::atomic<ULONGLONG> g_flugSelbst{0}, g_flugDurch{0};  // zuletzt so geflogen: mit eigener Figur, durch Blöcke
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
struct Mass { float b, h; };
std::atomic<Mass> g_mass{};         // Minecrafts Oberfläche in GUI-Punkten, 0 = unbekannt
std::atomic<bool> g_kreuzAus{false};
int g_massPlatz = 0, g_massFeld = 0, g_massWeg = 0;
const void* g_massTabelle = nullptr;
bool massLesen(const void* klient, Mass& m) {  // nur lesen
    __try {
        const auto* tabelle = lesen<const Byte* const*>(klient, 0);
        if (tabelle != g_massTabelle) {
            const Byte* f = lesen<const Byte*>(tabelle, g_massPlatz);
            static constexpr Byte kAnfang[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xB9};  // wie kKreuzAbfrage
            if (std::memcmp(f, kAnfang, sizeof kAnfang)) return false;
            g_massWeg = zahl(f + signaturen::kKreuzAbfrageFeld);
            g_massTabelle = tabelle;
        }
        m = lesen<Mass>(lesen<const void*>(klient, g_massWeg), g_massFeld);
        return m.b > 100 && m.h > 100 && m.b < 20000 && m.h < 20000;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void __fastcall meinKreuz(void* selbst, void* bild, void* klient, void* feld, void* e, void* f) {
    const ULONGLONG jetzt = GetTickCount64();
    ++g_fragenKreuz;
    g_kreuzZeit = jetzt;
    if (Mass m; g_massPlatz) g_mass = klient && massLesen(klient, m) ? m : Mass{};
    if (!(g_kreuzAus = jetzt - g_kreuzWeg < 500)) g_kreuz(selbst, bild, klient, feld, e, f);
}
// Unser Rahmen läuft über Minecrafts eigenen. Ist der in den Einstellungen aus, sagen wir an dieser einen Stelle trotzdem ja
__declspec(noinline) int __fastcall meinRahmen(void* selbst) {
    const void* zurueck = _ReturnAddress();
    const int echt = g_rahmen(selbst);
    if (zurueck != g_rahmenStelle) return echt;
    g_rahmenGewollt = echt == 1;
    return GetTickCount64() - g_rahmenAn < 500 ? 1 : echt;
}
int __fastcall meineAnsicht(void* selbst) {
    const int echt = g_ansicht(selbst);
    ++g_fragenAnsicht;
    g_ansichtEcht = echt;
    const ULONGLONG jetzt = GetTickCount64();
    return echt == 0 && (jetzt - g_frei < 250 || jetzt - g_flugSelbst < 250) ? 1 : echt;
}
void __fastcall meineFigur(void* selbst, void* spiel) {
    ++g_fragenFigur;
    if (GetTickCount64() - g_frei >= kNachlauf) g_figur(selbst, spiel);
}

// ---------- Gesperrte Trades ----------
using HandelFn = void(__fastcall*)(void*, void*, void*);               // selbst, Name der Angabe (std::string), Ablage der Angaben
using EintragFn = void(__fastcall*)(void*, const void*, const void*);  // Ablage, Name (Zeiger und Länge), Wert
HandelFn g_handel;
EintragFn g_eintrag;
std::atomic<ULONGLONG> g_handelZeit{0};
std::atomic<bool> g_handelKaputt{false};
std::atomic<unsigned> g_fragenHandel{0};

// nocf: die Funktion steht nicht in der Sprungliste des Spiels, ohne das beendet Windows das Spiel sofort (0xC0000409)
__declspec(guard(nocf)) __declspec(noinline) void eintragen(EintragFn f, void* ablage, const void* name, const void* wert) { f(ablage, name, wert); }
bool eintragenSicher(EintragFn f, const void* name, void* ablage, const void* wert) {
    __try {
        const struct { const void* t; size_t n; } n{lesen<size_t>(name, 24) > 15 ? lesen<const void*>(name, 0) : name, lesen<size_t>(name, 16)};
        eintragen(f, ablage, &n, wert);
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return false; }
}
void __fastcall meinHandel(void* selbst, void* name, void* ablage) {
    ++g_fragenHandel;
    static const bool ja = true;
    if (g_handelZeit && GetTickCount64() - g_handelZeit < 1000 && !g_handelKaputt) {
        if (eintragenSicher(g_eintrag, name, ablage, &ja)) return;
        g_handelKaputt = true;
    }
    g_handel(selbst, name, ablage);
}

// ---------- Chat ausblenden ----------
using HudFn = char(__fastcall*)(void*, void*, unsigned, void*, void*);  // selbst, ungenutzt, Zahl, Name (std::string), Ablage der Angaben
HudFn g_hud;
const Byte *g_hudSprung = nullptr, *g_hudOrtSprung = nullptr;
EintragFn g_hudEintrag, g_hudOrtEintrag;
std::atomic<ULONGLONG> g_chatZeit{0}, g_chatOrtZeit{0};
std::atomic<float> g_chatX{0}, g_chatY{0};
std::atomic<bool> g_chatKaputt{false};
std::atomic<unsigned> g_fragenChat{0};
char __fastcall meinHud(void* selbst, void* frei, unsigned zahl, void* name, void* ablage) {
    if (zahl == signaturen::kChatZahl) {
        ++g_fragenChat;
        if (GetTickCount64() - g_chatZeit < 1000 && !g_chatKaputt) {
            static const bool nein = false;
            if (eintragenSicher(g_hudEintrag, name, ablage, &nein)) return 1;
            g_chatKaputt = true;
        }
    } else if (zahl == signaturen::kChatOrtZahl && GetTickCount64() - g_chatOrtZeit < 1000 && !g_chatKaputt) {
        const float ort[2]{g_chatX, g_chatY};
        if (eintragenSicher(g_hudOrtEintrag, name, ablage, ort)) return 1;
        g_chatKaputt = true;
    }
    return g_hud(selbst, frei, zahl, name, ablage);
}

// ---------- Freecam ----------
using OrtFn = float*(__fastcall*)(void*, float*, void*, float);  // aus: x y z, dann ein Byte „vorhanden“
using StrahlFn = float*(__fastcall*)(void*, float*, const float*, const float*);
OrtFn g_kameraOrt;
void** g_kameraTabelle = nullptr;
std::atomic<unsigned> g_fragenKamera{0};
std::mutex g_flugSperre;  // schützt alles Folgende
Flug g_flug;
ULONGLONG g_flugZeit = 0;
float g_weg[3]{};         // Verschiebung der Kamera
std::string g_flugEnde;
std::atomic<bool> g_flugKaputt{false};
constexpr float kAbstand = .35f;  // so weit bleibt die Kamera von Blöcken weg

// Wie weit kommt man von p aus auf dieser Achse? false = Zugriff fehlgeschlagen
bool strahlSicher(void* selbst, const float* p, int achse, float& d) {
    __try {
        const auto strahl = reinterpret_cast<StrahlFn>(g_kameraTabelle[signaturen::kTabelleStrahl]);
        const float richtung = d < 0 ? -1.f : 1.f;
        const int u = (achse + 1) % 3, v = (achse + 2) % 3;
        float frei = std::abs(d);
        for (int i = 0; i < 5; ++i) {  // Mitte und vier Ecken, damit die Kamera nicht halb in einer Kante steckt
            float von[4]{p[0], p[1], p[2], 0}, bis[4], aus[8]{};
            if (i) { von[u] += i & 1 ? .2f : -.2f; von[v] += i & 2 ? .2f : -.2f; }
            std::memcpy(bis, von, sizeof bis);
            bis[achse] += d + richtung * kAbstand;
            strahl(selbst, aus, von, bis);
            if (*(reinterpret_cast<const Byte*>(aus) + 12) && std::abs(aus[achse]) < 1e8f) frei = std::min(frei, std::max(0.f, std::abs(aus[achse] - von[achse]) - kAbstand));
        }
        d = richtung * frei;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void fliege(void* selbst, float* aus) {
    static bool lief = false;
    static float start[3];
    static ULONGLONG beginn = 0;
    static LARGE_INTEGER vorher{};
    std::lock_guard s(g_flugSperre);
    const ULONGLONG jetzt = GetTickCount64();
    LARGE_INTEGER z, takt;
    QueryPerformanceCounter(&z);
    QueryPerformanceFrequency(&takt);
    const float dt = std::min(.05f, static_cast<float>(z.QuadPart - vorher.QuadPart) / static_cast<float>(takt.QuadPart));
    vorher = z;
    if (!g_flug.an || g_flugKaputt || jetzt - g_flugZeit > 250) { lief = false; return; }
    float fuss[3], drehung;
    {
        std::lock_guard o(g_ortSperre);
        if (!g_ortZeit || jetzt - g_ortZeit > 1000) return;
        fuss[0] = g_ort.x; fuss[1] = g_ort.y; fuss[2] = g_ort.z; drehung = g_ort.drehung * .0174533f;
    }
    for (int i = 0; i < 3; ++i) if (!(std::abs(aus[i] - fuss[i]) < 6)) return;  // Kamera hängt gerade an etwas anderem
    if (!lief) { lief = true; beginn = jetzt; std::memset(g_weg, 0, sizeof g_weg); }
    if (jetzt - beginn < 500) std::memcpy(start, fuss, sizeof start);  // beim Einschalten rutscht man noch ein Stück
    if (std::hypot(fuss[0] - start[0], fuss[2] - start[2]) > .6f || std::abs(fuss[1] - start[1]) > .6f) { g_flug.an = lief = false; g_flugEnde = "Off, you were moved"; return; }
    const float si = std::sin(drehung), co = std::cos(drehung), lang = std::max(1.f, std::hypot(g_flug.rechts, g_flug.vor)), w = g_flug.tempo * dt;
    const float schritt[3]{(-si * g_flug.vor - co * g_flug.rechts) / lang * w, g_flug.hoch * w, (co * g_flug.vor - si * g_flug.rechts) / lang * w};
    auto laenge = [](const float* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); };
    for (int i : {0, 2, 1}) {
        float d = schritt[i];
        if (std::abs(d) < 1e-5f) continue;
        const float p[3]{aus[0] + g_weg[0], fuss[1] + 1.62f + g_weg[1], aus[2] + g_weg[2]};
        if (g_flug.waende && !strahlSicher(selbst, p, i, d)) { g_flugKaputt = true; lief = false; return; }
        float neu[3]{g_weg[0], g_weg[1], g_weg[2]};
        neu[i] += d;
        if (laenge(neu) <= g_flug.weite || laenge(neu) < laenge(g_weg)) g_weg[i] = neu[i];
    }
    for (int i = 0; i < 3; ++i) aus[i] += g_weg[i];
}
float* __fastcall meinKameraOrt(void* selbst, float* aus, void* figur, float anteil) {
    float* r = g_kameraOrt(selbst, aus, figur, anteil);
    ++g_fragenKamera;
    if (*(reinterpret_cast<const Byte*>(aus) + 12)) fliege(selbst, aus);
    return r;
}
// In der Ansicht von hinten hält Minecraft den Abstand zur Figur ein und rückt vor Blöcken näher heran. Beim Flug durch Blöcke würde das Bild dauernd springen
StrahlFn g_strahl;
float* __fastcall meinStrahl(void* selbst, float* aus, const float* von, const float* bis) {
    float* r = g_strahl(selbst, aus, von, bis);
    if (GetTickCount64() - g_flugDurch < 250) *(reinterpret_cast<Byte*>(aus) + 12) = 0;
    return r;
}
// Die Plätze werden nur benutzt, wenn beide Funktionen genau so aussehen wie erwartet
Fund kameraFinden(const Byte* basis, const Fund& sichtfeld) {
    Fund f;
    f.fehler = "camera not found in this Minecraft version";
    if (sichtfeld.plaetze.size() != 1) return f;
    void** t = sichtfeld.plaetze[0] - signaturen::kTabelleSicht;
    const auto* nt = kopf(basis);
    auto passt = [&](int platz, std::initializer_list<const char*> sig) {
        const Byte* p = static_cast<const Byte*>(t[platz]);
        if (p < basis || p + 0x180 > basis + nt->OptionalHeader.SizeOfImage) return false;
        for (auto* m : sig) if (treffer({p, p + 0x180}, muster(m), 1).empty()) return false;
        return true;
    };
    if (!passt(signaturen::kTabelleOrt, {signaturen::kOrtAnfang, signaturen::kOrtEnde}) || !passt(signaturen::kTabelleStrahl, {signaturen::kStrahlAnfang, signaturen::kStrahlEnde})) return f;
    f.plaetze.push_back(t + signaturen::kTabelleOrt);
    f.fehler.clear();
    return f;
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

bool hudPruefen(const Byte* p) {
    const auto t = treffer({p, p + signaturen::kHudEintragWeit}, muster(signaturen::kHudEintrag));
    g_hudSprung = t.size() == 1 ? t[0] + signaturen::kHudEintragSprung : nullptr;
    g_hudOrtSprung = nullptr;
    if (const auto o = treffer({p, p + signaturen::kHudEintragWeit}, muster(signaturen::kHudOrt)); o.size() == 1) {
        const Byte* z = static_cast<const Byte*>(sprung(o[0] + signaturen::kHudOrtSprung));
        if (z > p && z < p + signaturen::kHudEintragWeit) if (const auto w = treffer({z, z + signaturen::kHudOrtWeit}, muster(signaturen::kHudOrtEintrag), 1); !w.empty()) g_hudOrtSprung = w[0] + signaturen::kHudOrtEintragSprung;
    }
    return g_hudSprung && g_hudOrtSprung;
}
Funde suchen(const unsigned char* basis) {
    Funde f{finde(basis, signaturen::kSichtfeld, 1, gradPruefen), finde(basis, signaturen::kHelligkeit, 4, nullptr), finde(basis, signaturen::kKreuz, 1, kreuzPruefen),
            finde(basis, signaturen::kAnsicht, 4, nullptr), finde(basis, signaturen::kFigur, 1, nullptr), {}, {}, finde(basis, signaturen::kHandelFrei, 1, nullptr), {}};
    f.kameraOrt = kameraFinden(basis, f.sichtfeld);
    f.realm = finde(basis, signaturen::kRealm, 2, nullptr);
    welt::realmStelle(f.realm.plaetze);
    f.hud = finde(basis, signaturen::kHudFrage, 1, hudPruefen);
    f.rahmen = finde(basis, signaturen::kRahmenWert, 4, nullptr);
    if (const auto t = imCode(basis, signaturen::kRahmenFrage, 2); t.size() == 1) f.rahmenStelle = t[0] + signaturen::kRahmenZurueck;
    else if (f.rahmen.fehler.empty()) f.rahmen.fehler = "looks different in this Minecraft version";
    weltrahmen::suchen(basis, f.rahmen);
    f.wege = wegeFinden(basis, f.sichtfeld.plaetze.empty() ? nullptr : static_cast<const Byte*>(*f.sichtfeld.plaetze[0]));
    welt::suchen(basis, f.wege.biom != nullptr);
    shulker::suchen(basis);
    itemtext::suchen(basis);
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
// Was in der Welt gezeichnet wird, muss wissen, ob man von hinten oder von vorn zusieht (F5)
void ansichtEinhaengen() {
    sichtfeldEinhaengen();
    if (g_funde.ansicht.fehler.empty()) einhaengen(g_funde.ansicht, reinterpret_cast<void*>(meineAnsicht), reinterpret_cast<void**>(&g_ansicht));
}
void helligkeitEinhaengen() { einhaengen(g_funde.helligkeit, reinterpret_cast<void*>(meineHelligkeit), reinterpret_cast<void**>(&g_helligkeit)); }
void kreuzEinhaengen() {
    if (!g_kreuz) {
        const Byte* f = static_cast<const Byte*>(*g_funde.kreuz.plaetze[0]);
        const auto a = treffer({f, f + 0x900}, muster(signaturen::kKreuzMass)), o = treffer({f, f + 0x900}, muster(signaturen::kKreuzOrt));
        if (a.size() == 1 && o.size() == 1) { g_massFeld = o[0][signaturen::kKreuzOrtFeld]; g_massPlatz = zahl(a[0] + signaturen::kKreuzMassPlatz); }
    }
    einhaengen(g_funde.kreuz, reinterpret_cast<void*>(meinKreuz), reinterpret_cast<void**>(&g_kreuz));
}
bool rahmenDa(std::string& grund) { return (grund = g_funde.rahmen.fehler).empty() && weltrahmen::da(grund); }
void rahmenEinhaengen() {
    ansichtEinhaengen();
    weltrahmen::einhaengen();
    g_rahmenStelle = g_funde.rahmenStelle;
    einhaengen(g_funde.rahmen, reinterpret_cast<void*>(meinRahmen), reinterpret_cast<void**>(&g_rahmen));
}
void rahmenAn() { g_rahmenAn = GetTickCount64(); }
bool rahmenGewollt() { return g_rahmenGewollt; }
void freelookEinhaengen() {
    einhaengen(g_funde.ansicht, reinterpret_cast<void*>(meineAnsicht), reinterpret_cast<void**>(&g_ansicht));
    einhaengen(g_funde.figur, reinterpret_cast<void*>(meineFigur), reinterpret_cast<void**>(&g_figur));
}
bool chatDa(std::string& grund) { return (grund = g_funde.hud.fehler).empty(); }
void chatEinhaengen() {
    g_hudEintrag = reinterpret_cast<EintragFn>(sprung(g_hudSprung));
    g_hudOrtEintrag = reinterpret_cast<EintragFn>(sprung(g_hudOrtSprung));
    g_chatKaputt = false;
    einhaengen(g_funde.hud, reinterpret_cast<void*>(meinHud), reinterpret_cast<void**>(&g_hud));
}
void chatWeg(bool weg) {
    if (g_chatKaputt) { g_chatZeit = 0; throw std::exception("hiding the chat failed"); }
    g_chatZeit = weg ? GetTickCount64() : 0;
}
void chatOrt(float x, float y) { g_chatX = x; g_chatY = y; g_chatOrtZeit = GetTickCount64(); }
bool handelDa(std::string& grund) { return sichtfeldDa(grund) && (grund = g_funde.handel.fehler).empty(); }
void handelEinhaengen() {
    const auto m = muster(signaturen::kHandelFrei);
    const Byte* f = static_cast<const Byte*>(g_handel ? reinterpret_cast<void*>(g_handel) : *g_funde.handel.plaetze[0]);
    const auto t = treffer({f, f + 0x180}, m, 1);
    if (t.empty()) throw std::exception("looks different in this Minecraft version");
    g_eintrag = reinterpret_cast<EintragFn>(sprung(t[0] + m.size()));
    g_handelKaputt = false;
    sichtfeldEinhaengen();
    einhaengen(g_funde.handel, reinterpret_cast<void*>(meinHandel), reinterpret_cast<void**>(&g_handel));
}
void handelFrei(bool frei) {
    if (g_handelKaputt) { g_handelZeit = 0; throw std::exception("changing the trade screen failed"); }
    g_handelZeit = frei ? GetTickCount64() : 0;
}
bool freecamDa(std::string& grund) { return ortDa(grund) && (grund = g_funde.kameraOrt.fehler).empty(); }
void freecamEinhaengen() {
    g_flugKaputt = false;
    ortEinhaengen();
    g_kameraTabelle = g_funde.kameraOrt.plaetze[0] - signaturen::kTabelleOrt;
    einhaengen(g_funde.kameraOrt, reinterpret_cast<void*>(meinKameraOrt), reinterpret_cast<void**>(&g_kameraOrt));
    einhaengen({{g_kameraTabelle + signaturen::kTabelleStrahl}, ""}, reinterpret_cast<void*>(meinStrahl), reinterpret_cast<void**>(&g_strahl));
    ansichtEinhaengen();
}
void freecam(const Flug& f) {
    std::lock_guard s(g_flugSperre);
    const bool da = f.an && !g_flugKaputt && g_ansichtEcht == 0;
    g_flugSelbst = da && f.selbst ? GetTickCount64() : 0;
    g_flugDurch = f.an && !g_flugKaputt && !f.waende ? GetTickCount64() : 0;
    g_flug = f;
    g_flugZeit = GetTickCount64();
}
std::string freecamEnde() {
    if (g_flugKaputt) throw std::exception("asking the game for blocks failed");
    std::lock_guard s(g_flugSperre);
    return std::exchange(g_flugEnde, {});
}
void freelook(bool an) { if (an) g_frei = GetTickCount64(); }
int ansicht() { return g_ansichtEcht; }
bool freelookLaeuft() { return GetTickCount64() - g_frei < kNachlauf; }
void kreuzWeg(bool weg) { g_kreuzWeg = weg ? GetTickCount64() : 0; }
bool kreuzAusgelassen() { return g_kreuzAus; }
bool guiMass(float& b, float& h) { const Mass m = g_mass; b = m.b; h = m.h; return m.b > 0; }
bool kreuzGefragt() { return GetTickCount64() - g_kreuzZeit < 250; }
void zoom(float f) { g_zeit = GetTickCount64(); g_zoom = f; }
void helligkeit(float w) { g_hell = w; }
std::string diagnose() {
    char b[440];
    std::snprintf(b, sizeof b, "Spiel: Sichtfeld %u-mal gefragt (zuletzt %.0f Grad), Helligkeit %u-mal, Fadenkreuz %u-mal, Ansicht %u-mal, Figur %u-mal, Kamera %u-mal, Handel %u-mal, Chat %u-mal, Ort %u-mal gelesen, Rahmen %u-mal gezeichnet%s%s", g_fragenSicht.load(), g_letztes * 57.2958f, g_fragenHell.load(), g_fragenKreuz.load(), g_fragenAnsicht.load(), g_fragenFigur.load(), g_fragenKamera.load(), g_fragenHandel.load(), g_fragenChat.load(), g_orte.load(), weltrahmen::gezeichnet(),
                  g_ortKaputt ? " (abgebrochen)" : "", biomDa() ? "" : ", Biom nicht gefunden");
    const Mass m = g_mass;
    return std::string(b) + (m.b > 0 ? ", Oberfläche " + std::to_string(m.b) + " x " + std::to_string(m.h) : ", Oberfläche unbekannt");
}

}  // namespace spiel
