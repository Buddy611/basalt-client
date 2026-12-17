#include "welt.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <stdexcept>
#include <unordered_map>
#include "signaturen.h"
#include "spiel.h"
#include "suche.h"

namespace welt {
namespace {
using namespace suche;

// ---------- Gefundene Stellen ----------
struct Stellen {
    int fach, haltbarkeit, itemName, hand, inventar, behaelter, level, weltDaten, weltName, oben, unten;
    int stueck, stueckDimension, tief, hoehen, geladen, geladenAb, block, tonFeld, tonPlatz, art, farbePlatz;
    int maler, malerSpieler, kamera, zielLevel, ziel, zielOrt, formArt, form, blockName, liste;
    void *schaden, *farbeFest, *ton;
} g;
std::string g_fehler[kGruppen]{"not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet"};
std::atomic<bool> g_an[kGruppen]{};
struct Zaehler { int fehler = 0; ULONGLONG pause = 0; };
Zaehler g_zaehler[kGruppen];
std::atomic<bool> g_kaputt[kGruppen]{};
std::atomic<ULONGLONG> g_wo[kGruppen]{};
std::atomic<unsigned> g_gelesen[kGruppen]{};

// Bestandteile eines Spielers liegen bei Minecraft in einer Ablage (EnTT). Kennzahl = FNV-1a vom Namen
constexpr unsigned kennzahl(const char* s) { unsigned long long h = 2166136261u; for (; *s; ++s) h = ((h ^ static_cast<unsigned char>(*s)) * 16777619u) & 0xFFFFFFFFu; return static_cast<unsigned>(h); }
constexpr unsigned kRuestungTeil = 0xB06141A9, kEffektTeil = 0xE6A1B550;
static_assert(kRuestungTeil == kennzahl("ActorEquipmentComponent") && kEffektTeil == kennzahl("MobEffectsComponent"));
constexpr int kEffektGroesse = 0xA8;

// ---------- Rohdaten: nur einfache Werte, damit __try erlaubt ist ----------
struct RohDing { char name[64]; int anzahl, schaden, hoechstens; };
struct RohHabe { RohDing ruestung[4], hand, inventar[37]; };  // 36 = zweite Hand
struct RohEffekt { int id, dauer, stufe; };
struct RohEffekte { int zahl; RohEffekt e[40]; };
struct RohBlick { bool da; float fuss[3], drehung, neigung; int oben, unten; char welt[96]; };
struct RohZiel { bool da; int ort[3], seite; float umriss[6]; char name[64]; bool frei[6]; };
constexpr int kSpielerMax = 200;
struct RohListe { int zahl; char name[kSpielerMax][40]; };
struct RohStueck { bool da; std::uint32_t farbe[256]; short hoehe[256]; };

const Byte* teilVon(const void* spieler, unsigned kenn, int groesse) {
    const void* ablage = lesen<void*>(spieler, 0x10);
    const unsigned id = lesen<unsigned>(spieler, 0x18);
    const Byte *koerbe = lesen<const Byte*>(ablage, 0x48), *ende = lesen<const Byte*>(ablage, 0x50), *liste = lesen<const Byte*>(ablage, 0x68);
    const auto zahl = static_cast<unsigned>((ende - koerbe) / 8);
    if (!zahl || zahl > 1u << 20) return nullptr;
    size_t n = lesen<size_t>(koerbe + 8ull * ((zahl - 1) & kenn), 0);
    const Byte* eintrag = nullptr;
    for (int i = 0; i < 10000 && n != ~size_t{0}; ++i) {
        const Byte* e = liste + n * 32;
        if (lesen<unsigned>(e, 8) == kenn) { eintrag = e; break; }
        n = lesen<size_t>(e, 0);
    }
    if (!eintrag) return nullptr;
    const void* topf = lesen<void*>(eintrag, 0x10);
    if (!topf) return nullptr;
    const Byte *seiten = lesen<const Byte*>(topf, 8), *seitenEnde = lesen<const Byte*>(topf, 0x10);
    const unsigned nr = id & 0x3FFFF;
    if (nr >> 11 >= static_cast<size_t>(seitenEnde - seiten) / 8) return nullptr;
    const void* seite = lesen<void*>(seiten + 8ull * (nr >> 11), 0);
    if (!seite) return nullptr;
    const unsigned platz = lesen<unsigned>(seite, static_cast<int>(nr & 0x7FF) * 4);
    if (((id & 0xFFFC0000) ^ platz) > 0x3FFFE) return nullptr;
    const unsigned stelle = platz & 0x3FFFF;
    const Byte* inhalt = lesen<const Byte*>(lesen<const Byte*>(topf, 0x50) + 8ull * (stelle >> 7), 0);
    return inhalt ? inhalt + static_cast<size_t>(stelle & 0x7F) * static_cast<size_t>(groesse) : nullptr;
}
__declspec(guard(nocf)) void dingRoh(const void* stapel, RohDing& r) {
    r = {};
    const void* halter = stapel ? lesen<void*>(stapel, 8) : nullptr;
    void* item = halter ? lesen<void*>(halter, 0) : nullptr;
    const int anzahl = item ? lesen<unsigned char>(stapel, 0x22) : 0;
    if (!anzahl) return;
    kennung(static_cast<const Byte*>(item) + g.itemName, r.name);
    r.anzahl = anzahl;
    r.hoechstens = lesen<short(__fastcall*)(void*)>(lesen<void*>(item, 0), g.haltbarkeit)(item);
    if (r.hoechstens <= 0) { r.hoechstens = 0; return; }
    void* zusatz = lesen<void*>(stapel, 0x10);
    if (!zusatz) return;
    const struct { const char* t; size_t n; } name{"Damage", 6};
    const void* wert = reinterpret_cast<void*(__fastcall*)(void*, const void*)>(g.schaden)(zusatz, &name);
    if (wert) r.schaden = lesen<short>(wert, 8);
}
__declspec(guard(nocf)) const void* fach(void* behaelter, int nr) { return lesen<const void*(__fastcall*)(void*, int)>(lesen<void*>(behaelter, 0), g.fach)(behaelter, nr); }
void habeRoh(void* spieler, RohHabe& r) {
    if (const void* t = teilVon(spieler, kRuestungTeil, 16)) {
        if (void* b = lesen<void*>(t, 8)) for (int i = 0; i < 4; ++i) dingRoh(fach(b, i), r.ruestung[i]);
        if (void* h = lesen<void*>(t, 0)) dingRoh(fach(h, 1), r.inventar[36]);
    }
    dingRoh(ruf(spieler, g.hand), r.hand);
    void* inventar = lesen<void*>(spieler, g.inventar);
    if (void* b = inventar ? lesen<void*>(inventar, g.behaelter) : nullptr) for (int i = 0; i < 36; ++i) dingRoh(fach(b, i), r.inventar[i]);
}
void effekteRoh(void* spieler, RohEffekte& r) {
    const void* t = teilVon(spieler, kEffektTeil, 24);
    if (!t) return;
    const Byte *e = lesen<const Byte*>(t, 0), *ende = lesen<const Byte*>(t, 8);
    for (; e && e < ende && r.zahl < 40; e += kEffektGroesse) {
        const int id = lesen<int>(e, 0);
        if (id > 0 && id < 100) { r.e[r.zahl].id = id; r.e[r.zahl].dauer = lesen<int>(e, 4); r.e[r.zahl].stufe = lesen<int>(e, 0x20); ++r.zahl; }
    }
}
void* weltVon(void* spieler, const spiel::Wege& w) { void* d = w.biom ? lesen<void*>(spieler, w.dimension) : nullptr; return d ? ruf(d, w.welt) : nullptr; }
void blickRoh(void* spieler, const spiel::Wege& w, bool mitWelt, RohBlick& r) {
    const void *k = lesen<void*>(spieler, w.koerper), *d = lesen<void*>(spieler, w.drehung);
    if (!k || !d) return;
    r.fuss[0] = (lesen<float>(k, 0) + lesen<float>(k, 12)) / 2; r.fuss[1] = lesen<float>(k, 4); r.fuss[2] = (lesen<float>(k, 8) + lesen<float>(k, 20)) / 2;
    r.neigung = lesen<float>(d, 0); r.drehung = lesen<float>(d, 4);
    for (float v : r.fuss) if (!(std::abs(v) < 1e8f)) return;
    if (!(std::abs(r.neigung) < 1000) || !(std::abs(r.drehung) < 1e6f)) return;
    r.da = true;
    if (!mitWelt) return;
    if (const void* b = weltVon(spieler, w)) { r.oben = lesen<short>(b, g.oben); r.unten = lesen<short>(b, g.unten); }
    void* level = lesen<void*>(spieler, g.level);
    const Byte* daten = level ? static_cast<const Byte*>(ruf(level, g.weltDaten)) : nullptr;
    if (!daten) return;
    const Byte* name = daten + g.weltName;
    const size_t n = lesen<size_t>(name, 16), platz = lesen<size_t>(name, 24);
    if (n > 4096 || platz < n) return;
    const char* t = platz > 15 ? lesen<const char*>(name, 0) : reinterpret_cast<const char*>(name);
    if (t) std::memcpy(r.welt, t, n < sizeof r.welt - 1 ? n : sizeof r.welt - 1);
}
// Ort der Kamera, den Minecraft auch für seinen eigenen Rahmen benutzt
bool kameraRoh(void* klient, const float (&fuss)[3], float (&k)[3]) {
    const void* maler = g.kamera ? ruf(klient, g.maler) : nullptr;
    const void* spieler = maler ? lesen<void*>(maler, g.malerSpieler) : nullptr;
    if (!spieler) return false;
    for (int i = 0; i < 3; ++i) { k[i] = lesen<float>(spieler, g.kamera + 4 * i); if (!(std::abs(k[i] - fuss[i]) < 160)) return false; }  // weiter weg kann sie nicht sein
    return true;
}
void textRoh(const void* wo, char* aus, size_t platz) {  // std::string des Spiels
    const size_t n = lesen<size_t>(wo, 16), gross = lesen<size_t>(wo, 24);
    if (n > 4096 || gross < n) return;
    if (const char* t = gross > 15 ? lesen<const char*>(wo, 0) : static_cast<const char*>(wo)) std::memcpy(aus, t, n < platz - 1 ? n : platz - 1);
}
// Name und Umriss des Blocks. false = kein glaubwürdiger Umriss (z. B. Luft)
__declspec(guard(nocf)) bool formRoh(void* b, const int (&ort)[3], float (&aus)[6], char (&name)[64]) {
    const void* block = lesen<const void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.block)(b, ort);
    void* art = block ? lesen<void*>(block, g.formArt) : nullptr;
    if (!art) return false;
    kennung(static_cast<const Byte*>(art) + g.blockName, name);
    float puffer[6]{};
    const float* u = lesen<const float*(__fastcall*)(void*, const void*, void*, const int*, float*)>(lesen<void*>(art, 0), g.form)(art, block, b, ort, puffer);
    if (!u) return false;
    for (int i = 0; i < 3; ++i) { const float o = static_cast<float>(ort[i]); if (!(u[i] > o - 2 && u[i + 3] < o + 3 && u[i + 3] > u[i])) return false; }
    std::memcpy(aus, u, sizeof aus);
    return true;
}
bool verdeckt(const float (&u)[6], const int (&ort)[3], const char* name) {  // ganzer Block, durch den man nicht sieht
    for (int i = 0; i < 6; ++i) if (std::abs(u[i] - static_cast<float>(ort[i % 3] + i / 3)) > .01f) return false;
    for (const char* w : {":air", "water", "lava", "glass", "leaves", "ice", "barrier", "light_block", "spawner", "slime", "honey_block"}) if (std::strstr(name, w)) return false;
    return true;
}
void zielRoh(void* klient, void* spieler, const spiel::Wege& w, RohZiel& r) {
    void* level = ruf(klient, g.zielLevel);
    const void* t = level ? ruf(level, g.ziel) : nullptr;
    if (!t || lesen<int>(t, g.zielOrt - 8)) return;  // 0 = Block, sonst Wesen, zu weit weg oder nichts
    r.seite = lesen<unsigned char>(t, g.zielOrt - 4);
    const void* k = lesen<void*>(spieler, w.koerper);
    if (!k || r.seite > 5) return;
    for (int i = 0; i < 3; ++i) { r.ort[i] = lesen<int>(t, g.zielOrt + 4 * i); if (!(std::abs(static_cast<float>(r.ort[i]) - lesen<float>(k, 4 * i)) < 30)) return; }
    void* b = weltVon(spieler, w);
    if (!b) return;
    if (!formRoh(b, r.ort, r.umriss, r.name)) for (int i = 0; i < 6; ++i) r.umriss[i] = static_cast<float>(r.ort[i % 3] + i / 3);  // kein eigener Umriss: ganzer Block
    if (!r.name[0]) return;
    for (int s = 0; s < 6; ++s) {  // Seite 0 = -x, 1 = +x, 2 = unten, 3 = oben, 4 = -z, 5 = +z
        const int a = s / 2, plus = s & 1;
        r.frei[s] = true;
        if (std::abs(r.umriss[a + 3 * plus] - static_cast<float>(r.ort[a] + plus)) > .01f) continue;  // reicht nicht bis zum Nachbarn
        int o[3]{r.ort[0], r.ort[1], r.ort[2]};
        o[a] += plus ? 1 : -1;
        float u[6]{};
        char name[64]{};
        r.frei[s] = !(formRoh(b, o, u, name) && verdeckt(u, o, name));
    }
    static constexpr int kSeite[6]{2, 3, 4, 5, 0, 1};  // Minecrafts Reihenfolge: unten, oben, Norden, Süden, Westen, Osten
    r.frei[kSeite[r.seite]] = true;  // dort trifft der Blick, also sieht man sie
    r.da = true;
}
void listeRoh(void* spieler, RohListe& r) {
    void* level = lesen<void*>(spieler, g.level);
    const void* liste = level ? ruf(level, g.liste) : nullptr;
    const void* kopf = liste ? lesen<void*>(liste, 8) : nullptr;
    if (!kopf) return;
    const size_t zahl = lesen<size_t>(liste, 0x10);
    for (const void* k = lesen<void*>(kopf, 0); k && k != kopf && r.zahl < kSpielerMax && static_cast<size_t>(r.zahl) < zahl; k = lesen<void*>(k, 0)) textRoh(static_cast<const Byte*>(k) + 0x38, r.name[r.zahl++], sizeof r.name[0]);
}
struct Ton { float r, g, b, a; };
__declspec(guard(nocf)) void farbeVon(void* b, const void* block, const int* ort, Ton& t) {
    t = {};
    if (const void* fest = reinterpret_cast<const void*(__fastcall*)(const void*)>(g.farbeFest)(block)) {
        void* ton = reinterpret_cast<void*(__fastcall*)(unsigned char)>(g.ton)(lesen<unsigned char>(fest, g.tonFeld));
        lesen<void*(__fastcall*)(void*, Ton*, void*, const int*)>(lesen<void*>(ton, 0), g.tonPlatz)(ton, &t, b, ort);
        t.r *= lesen<float>(fest, 0); t.g *= lesen<float>(fest, 4); t.b *= lesen<float>(fest, 8); t.a *= lesen<float>(fest, 12);
        return;
    }
    void* art = lesen<void*>(block, g.art);
    lesen<void*(__fastcall*)(void*, Ton*, void*, const int*, const void*)>(lesen<void*>(art, 0), g.farbePlatz)(art, &t, b, ort, block);
}
// Durchsichtig ist für Minecraft nur Farbe und Deckkraft 0 zusammen: Gras, Laub und Wasser (Farbe nach Biom) haben Deckkraft 0
bool sichtbar(const Ton& t) { return t.r >= 1 / 255.f || t.g >= 1 / 255.f || t.b >= 1 / 255.f || t.a >= 1 / 255.f; }
std::uint32_t achtBit(float v) { return static_cast<std::uint32_t>(!(v > 0) ? 0 : v >= 1 ? 255 : v * 255 + .5f); }
// Ein Stück der Oberfläche: je Spalte der höchste Block, der auf einer Karte zu sehen wäre
__declspec(guard(nocf)) void stueckRoh(void* spieler, const spiel::Wege& w, int sx, int sz, RohStueck& r) {
    void* b = weltVon(spieler, w);
    if (!b) return;
    int ort[3]{sx * 16, 0, sz * 16};
    const void* s = lesen<void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.stueck)(b, ort);
    if (!s || lesen<unsigned char>(s, g.geladen) < g.geladenAb) return;
    const int unten = lesen<short>(b, g.unten), tief = lesen<short>(lesen<void*>(s, g.stueckDimension), g.tief);
    const auto block = lesen<const void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.block);
    for (int i = 0; i < 256; ++i) {
        ort[0] = sx * 16 + (i & 15); ort[2] = sz * 16 + (i >> 4);
        Ton t{};
        ort[1] = tief + lesen<short>(s, g.hoehen + i * 2);
        for (int n = 0; n < 6 && ort[1] >= unten; ++n, --ort[1]) {
            if (const void* k = block(b, ort)) farbeVon(b, k, ort, t);
            if (sichtbar(t)) break;
        }
        r.farbe[i] = !sichtbar(t) ? 0 : achtBit(t.r) | achtBit(t.g) << 8 | achtBit(t.b) << 16 | 0xFF000000u;
        r.hoehe[i] = static_cast<short>(ort[1]);
    }
    r.da = true;
}

int merke(Gruppe n, EXCEPTION_POINTERS* e) { g_wo[n] = reinterpret_cast<ULONGLONG>(e->ExceptionRecord->ExceptionAddress); return EXCEPTION_EXECUTE_HANDLER; }
void* spielerRoh(void* kamera, const spiel::Wege& w, void*& k) { k = lesen<void*>(kamera, w.klient); return k ? ruf(k, w.spieler) : nullptr; }
#define SICHER(gruppe, name, parameter, tun) bool name parameter { __try { tun; return true; } __except (merke(gruppe, GetExceptionInformation())) { return false; } }
SICHER(Sicht, spielerSicher, (void* k, const spiel::Wege& w, void*& klient, void*& s), s = spielerRoh(k, w, klient))
// Hauptobjekt des Spiels: steht als Zeiger im Klienten. Erkannt wird es daran, dass seine Funktionstabelle genau die gefundene Abfrage enthält
std::vector<void**> g_realmPlaetze;
int g_realmVerwaltung, g_realmWeg, g_realmStand, g_realmZahl, g_realmFeld = 0;
bool istHauptobjekt(const void* p, const std::vector<void**>& plaetze) {
    __try {
        if (!p || reinterpret_cast<size_t>(p) % 8) return false;
        const Byte* tabelle = lesen<const Byte*>(p, 0);
        for (size_t i = 0; i < plaetze.size(); ++i) if (tabelle + 8 * signaturen::kRealmPlatz == reinterpret_cast<const Byte*>(plaetze[i])) return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return false;
}
int realmRoh(const void* klient) {
    __try {
        const void* spiel = g_realmFeld ? lesen<void*>(klient, g_realmFeld) : nullptr;
        if (!istHauptobjekt(spiel, g_realmPlaetze)) {
            g_realmFeld = 0;
            for (int a = 0x100; a < 0x400 && !g_realmFeld; a += 8) if (istHauptobjekt(spiel = lesen<void*>(klient, a), g_realmPlaetze)) g_realmFeld = a;
            if (!g_realmFeld) return -1;
        }
        const void* v = lesen<void*>(spiel, g_realmVerwaltung);
        if (!v || lesen<unsigned char>(v, g_realmWeg)) return 0;
        const void* stand = lesen<void*>(v, g_realmStand);
        return stand && lesen<int>(stand, g_realmZahl) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
SICHER(Sicht, kameraSicher, (void* klient, const float (&fuss)[3], float (&k)[3], bool& da), da = kameraRoh(klient, fuss, k))
SICHER(Ziel, zielSicher, (void* klient, void* s, const spiel::Wege& w, RohZiel& r), zielRoh(klient, s, w, r))
SICHER(Liste, listeSicher, (void* s, RohListe& r), listeRoh(s, r))
SICHER(Items, habeSicher, (void* s, RohHabe& r), habeRoh(s, r))
SICHER(Effekte, effekteSicher, (void* s, RohEffekte& r), effekteRoh(s, r))
SICHER(Sicht, blickSicher, (void* s, const spiel::Wege& w, bool m, RohBlick& r), blickRoh(s, w, m, r))
SICHER(Karte, stueckSicher, (void* s, const spiel::Wege& w, int x, int z, RohStueck& r), stueckRoh(s, w, x, z, r))
#undef SICHER

// ---------- Gelesene Werte ----------
std::mutex g_sperre;
Habe g_habe; ULONGLONG g_habeZeit = 0;
std::vector<Effekt> g_effekte; ULONGLONG g_effekteZeit = 0;
Blick g_blick; ULONGLONG g_blickZeit = 0;
Zielblock g_ziel; ULONGLONG g_zielZeit = 0; bool g_zielDa = false;
std::vector<std::string> g_spieler; ULONGLONG g_spielerZeit = 0;
bool g_decke = false;
struct Stueck { std::uint32_t farbe[256]; short hoehe[256]; ULONGLONG zeit; };
std::unordered_map<long long, Stueck> g_karte;
std::string g_karteWelt; int g_karteDimension = -1;
long long schluessel(int x, int z) { return static_cast<long long>((static_cast<unsigned long long>(static_cast<unsigned>(x)) << 32) | static_cast<unsigned>(z)); }

// Erst drei Fehler in Folge zählen: beim Verlassen einer Welt kann einer vorkommen
bool gezaehlt(Gruppe n, bool ok, ULONGLONG jetzt) {
    auto& z = g_zaehler[n];
    if (ok) { z.fehler = 0; ++g_gelesen[n]; return true; }
    z.pause = jetzt + 300;
    if (++z.fehler >= 3) { z.fehler = 0; g_kaputt[n] = true; }
    return false;
}
bool dran(Gruppe n, ULONGLONG jetzt) { return g_an[n] && !g_kaputt[n] && g_fehler[n].empty() && jetzt >= g_zaehler[n].pause; }
void wirf(Gruppe n) {
    if (!g_kaputt[n]) return;
    HMODULE m = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(g_wo[n].load()), &m);
    char b[96];
    std::snprintf(b, sizeof b, "reading the game failed at %s+0x%llX", m == GetModuleHandleW(nullptr) ? "game" : "client", g_wo[n] - reinterpret_cast<ULONGLONG>(m));
    throw std::runtime_error(b);
}
Ding ding(const RohDing& r) { return {r.name, r.anzahl, r.schaden, r.hoechstens}; }
double sekunden() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

// Minecraft bewegt den Spieler 20-mal je Sekunde, dazwischen gleitet die Kamera. Genauso gleiten hier die Markierungen
void gleiten(float (&p)[3]) {
    static float alt[3], neu[3];
    static double zeit = 0;
    const double t = sekunden();
    if (std::memcmp(neu, p, sizeof neu)) {
        const float f = static_cast<float>(std::min(1.0, (t - zeit) / .05));
        bool weit = false;
        for (int i = 0; i < 3; ++i) { alt[i] += (neu[i] - alt[i]) * f; neu[i] = p[i]; weit = weit || std::abs(neu[i] - alt[i]) > 8; }
        if (weit) std::memcpy(alt, neu, sizeof alt);  // teleportiert
        zeit = t;
    }
    const float f = static_cast<float>(std::min(1.0, (t - zeit) / .05));
    for (int i = 0; i < 3; ++i) p[i] = alt[i] + (neu[i] - alt[i]) * f;
}

constexpr int kRadius = 8;  // Stücke um den Spieler
// Höchstens ein Stück je Bild, damit das Spiel flüssig bleibt. Die Karte ändert nur dieser Faden, Lesen hier also ohne Sperre
void karteLesen(void* spieler, const spiel::Wege& w, ULONGLONG jetzt) {
    static std::unordered_map<long long, ULONGLONG> gefragt;
    static ULONGLONG zuletzt = 0;  // manche Bilder fragen die Kamera mehrmals
    if (g_blickZeit != jetzt || jetzt - zuletzt < 10) return;
    zuletzt = jetzt;
    if (g_karteWelt != g_blick.welt || g_karteDimension != g_blick.dimension) {
        std::lock_guard s(g_sperre);
        g_karte.clear(); gefragt.clear(); g_karteWelt = g_blick.welt; g_karteDimension = g_blick.dimension;
    }
    if (g_decke) return;  // Nether: von oben sieht man nur die Decke
    const int mx = static_cast<int>(std::floor(g_blick.x)) >> 4, mz = static_cast<int>(std::floor(g_blick.z)) >> 4;
    if (gefragt.size() > 4000) gefragt.clear();
    // Erst fehlende von innen nach außen, dann die ältesten. Was noch nicht geladen ist, wird höchstens jede Sekunde wieder gefragt
    int bx = 0, bz = 0;
    double best = 1e18;
    for (int z = -kRadius; z <= kRadius; ++z) for (int x = -kRadius; x <= kRadius; ++x) {
        const int q = x * x + z * z;
        if (q > kRadius * kRadius + 4) continue;
        const long long k = schluessel(mx + x, mz + z);
        const auto f = gefragt.find(k);
        if (f != gefragt.end() && jetzt - f->second < 1000) continue;
        const auto da = g_karte.find(k);
        double wert = q;
        if (da != g_karte.end()) {
            const double alter = static_cast<double>(jetzt - da->second.zeit) / 1000;
            if (alter < (q < 5 ? 2 : 15)) continue;
            wert = 1000 + q - alter;
        }
        if (wert < best) { best = wert; bx = mx + x; bz = mz + z; }
    }
    if (best > 1e17) return;
    static RohStueck r;
    r.da = false;
    gefragt[schluessel(bx, bz)] = jetzt;
    if (!gezaehlt(Karte, stueckSicher(spieler, w, bx, bz, r), jetzt) || !r.da) return;
    std::lock_guard s(g_sperre);
    if (g_karte.size() > 1500) std::erase_if(g_karte, [&](const auto& e) { const int x = static_cast<int>(e.first >> 32), z = static_cast<int>(static_cast<unsigned>(e.first)); return std::abs(x - mx) > 12 || std::abs(z - mz) > 12; });
    auto& z = g_karte[schluessel(bx, bz)];
    std::memcpy(z.farbe, r.farbe, sizeof z.farbe); std::memcpy(z.hoehe, r.hoehe, sizeof z.hoehe);
    z.zeit = jetzt;
}
}  // namespace

void suchen(const unsigned char* basis, bool dimensionDa) {
    auto eine = [&](const char* sig) -> const Byte* { const auto t = imCode(basis, sig, 2); return t.size() == 1 ? t[0] : nullptr; };
    auto feld = [](int v) { return v > 0 && v < 0x4000; };
    auto platz = [](int v) { return v >= 0 && v < 0x4000 && v % 8 == 0; };
    g = {};
    for (auto& f : g_fehler) f = "not found in this Minecraft version";
    const Byte *ruestung = eine(signaturen::kRuestung), *schaden = eine(signaturen::kSchaden), *halt = eine(signaturen::kHaltbarkeit), *name = eine(signaturen::kItemName),
               *hand = eine(signaturen::kHand), *inventar = eine(signaturen::kInventar);
    const Byte* f = schaden ? anfang(basis, schaden) : nullptr;
    const auto fachT = f ? treffer({f, schaden}, muster(signaturen::kFach), 3) : std::vector<const Byte*>{};
    if (ruestung && schaden && halt && name && hand && inventar && fachT.size() == 1) {
        g.schaden = sprung(schaden + signaturen::kSchadenFunktion);
        g.fach = fachT[0][signaturen::kFachPlatz];
        g.haltbarkeit = zahl(halt + signaturen::kHaltbarkeitPlatz);
        g.itemName = zahl(name + signaturen::kItemNameFeld); g.hand = zahl(hand + signaturen::kHandPlatz);
        g.inventar = zahl(inventar + signaturen::kInventarFeld); g.behaelter = zahl(inventar + signaturen::kInventarBehaelter);
        if (platz(g.fach) && platz(g.haltbarkeit) && feld(g.itemName) && platz(g.hand) && feld(g.inventar) && feld(g.behaelter)) g_fehler[Items].clear();
    }
    if (ruestung && eine(signaturen::kEffekte) && eine(signaturen::kEffektFelder)) g_fehler[Effekte].clear();
    const Byte *welt = eine(signaturen::kWeltName), *grenzen = eine(signaturen::kGrenzen);
    if (welt && grenzen && dimensionDa) {
        g.level = zahl(welt + signaturen::kWeltNameLevel); g.weltDaten = zahl(welt + signaturen::kWeltNamePlatz); g.weltName = zahl(welt + signaturen::kWeltNameFeld);
        g.oben = grenzen[signaturen::kGrenzenOben]; g.unten = grenzen[signaturen::kGrenzenUnten];
        if (feld(g.level) && platz(g.weltDaten) && feld(g.weltName)) g_fehler[Sicht].clear();
    }
    const Byte *stueck = eine(signaturen::kStueck), *geladen = eine(signaturen::kGeladen), *farbe = eine(signaturen::kFarbe);
    const auto selbst = imCode(basis, signaturen::kFarbeSelbst, 3);
    if (farbe) g.block = farbe[signaturen::kFarbeBlock];
    if (const Byte *maler = eine(signaturen::kMaler), *kamera = eine(signaturen::kKamera); maler && kamera) {
        g.maler = zahl(maler + signaturen::kMalerPlatz); g.malerSpieler = zahl(maler + signaturen::kMalerSpieler); g.kamera = zahl(kamera + signaturen::kKameraFeld);
        if (!platz(g.maler) || !feld(g.malerSpieler) || !feld(g.kamera)) g.kamera = 0;
    }
    const Byte *zl = eine(signaturen::kZielLevel), *zi = eine(signaturen::kZiel), *form = eine(signaturen::kForm), *bn = eine(signaturen::kBlockName);
    if (g_fehler[Sicht].empty() && farbe && g.kamera && zl && zi && form && bn && anfang(basis, zl) == anfang(basis, zi)) {
        g.zielLevel = zahl(zl + signaturen::kZielLevelPlatz); g.ziel = zahl(zi + signaturen::kZielPlatz); g.zielOrt = zi[signaturen::kZielOrt];
        g.formArt = form[signaturen::kFormArt]; g.form = form[signaturen::kFormPlatz]; g.blockName = zahl(bn + signaturen::kBlockNameFeld) - 8;  // davor steht die Prüfzahl
        if (platz(g.zielLevel) && platz(g.ziel) && g.zielOrt >= 0x18 && platz(g.block) && platz(g.formArt) && platz(g.form) && feld(g.blockName)) g_fehler[Ziel].clear();
    }
    if (const auto li = imCode(basis, signaturen::kListe, 4); !li.empty() && g_fehler[Sicht].empty()) {
        g.liste = zahl(li[0] + signaturen::kListePlatz);
        bool gleich = platz(g.liste);
        for (auto* p : li) gleich = gleich && zahl(p + signaturen::kListePlatz) == g.liste && zahl(p + signaturen::kListeLevel) == g.level;
        if (gleich) g_fehler[Liste].clear();
    }
    if (g_fehler[Sicht].empty() && stueck && geladen && farbe && !selbst.empty()) {
        g.stueck = zahl(stueck + signaturen::kStueckPlatz); g.stueckDimension = stueck[signaturen::kStueckDimension];
        g.tief = zahl(stueck + signaturen::kStueckTief); g.hoehen = zahl(stueck + signaturen::kStueckHoehen);
        g.geladen = zahl(geladen + signaturen::kGeladenFeld); g.geladenAb = geladen[signaturen::kGeladenStufe];
        g.farbeFest = sprung(farbe + signaturen::kFarbeFest); g.tonFeld = farbe[signaturen::kFarbeTonFeld];
        g.ton = sprung(farbe + signaturen::kFarbeTon); g.tonPlatz = farbe[signaturen::kFarbeTonPlatz];
        g.art = selbst[0][signaturen::kFarbeArt]; g.farbePlatz = zahl(selbst[0] + signaturen::kFarbeSelbstPlatz);
        bool gleich = true;
        for (auto* p : selbst) gleich = gleich && p[signaturen::kFarbeArt] == g.art && zahl(p + signaturen::kFarbeSelbstPlatz) == g.farbePlatz;
        if (gleich && platz(g.stueck) && feld(g.tief) && feld(g.hoehen) && feld(g.geladen) && platz(g.block) && platz(g.tonPlatz) && platz(g.farbePlatz)) g_fehler[Karte].clear();
    }
}
const std::string& fehler(Gruppe n) { return g_fehler[n]; }
void an(Gruppe n, bool an) { if (an && !g_an[n]) g_kaputt[n] = false; g_an[n] = an; }

void abtasten(void* kamera, const spiel::Wege& w, float sichtfeld) {
    const ULONGLONG jetzt = GetTickCount64();
    static ULONGLONG itemZeit = 0, weltZeit = 0, listeZeit = 0;
    const bool sicht = dran(Sicht, jetzt), items = jetzt - itemZeit >= 100;
    const bool ziel = dran(Ziel, jetzt), liste = dran(Liste, jetzt) && jetzt - listeZeit >= 200;
    if (!kamera || !w.fehler.empty() || !(sicht || ziel || liste || (items && (dran(Items, jetzt) || dran(Effekte, jetzt))))) return;
    void *spieler = nullptr, *klient = nullptr;
    if (!spielerSicher(kamera, w, klient, spieler) || !spieler) return;
    if (sicht) {
        static int dimension = 0;
        static std::string name;
        static int oben = 0, unten = 0, kameraFehler = 0, realm = -1;
        const bool mitWelt = jetzt - weltZeit >= 500;
        RohBlick r{};
        if (gezaehlt(Sicht, blickSicher(spieler, w, mitWelt, r), jetzt) && r.da) {
            if (mitWelt) { weltZeit = jetzt; realm = g_realmPlaetze.empty() ? -1 : realmRoh(klient); name = r.welt; oben = r.oben; unten = r.unten; dimension = r.unten < 0 ? 0 : r.oben && r.oben <= 128 ? 1 : 2; }  // Oberwelt reicht unter 0, Nether hört bei 128 auf
            float k[3]{};
            bool mitKamera = false;
            if (kameraFehler < 3) { if (kameraSicher(klient, r.fuss, k, mitKamera)) kameraFehler = 0; else { mitKamera = false; ++kameraFehler; } }
            gleiten(r.fuss);
            std::lock_guard s(g_sperre);
            g_blick = {r.fuss[0], r.fuss[1] + 1.62f, r.fuss[2], r.drehung, r.neigung, sichtfeld, dimension, name, {r.fuss[0], r.fuss[1] + 1.62f, r.fuss[2]}, oben, unten, realm};
            if (mitKamera) std::memcpy(g_blick.kamera, k, sizeof k);
            g_decke = dimension == 1;
            g_blickZeit = jetzt;
        }
        if (dran(Karte, jetzt)) karteLesen(spieler, w, jetzt);
    }
    if (ziel) {
        RohZiel r{};
        if (gezaehlt(Ziel, zielSicher(klient, spieler, w, r), jetzt)) {
            std::lock_guard s(g_sperre);
            g_zielDa = r.da; g_zielZeit = jetzt;
            if (r.da) { std::memcpy(g_ziel.ort, r.ort, sizeof r.ort); std::memcpy(g_ziel.umriss, r.umriss, sizeof r.umriss); std::memcpy(g_ziel.frei, r.frei, sizeof r.frei); g_ziel.seite = r.seite; g_ziel.name = r.name; }
        }
    }
    if (liste) {
        static RohListe r;
        r = {};
        listeZeit = jetzt;
        if (gezaehlt(Liste, listeSicher(spieler, r), jetzt)) {
            std::lock_guard s(g_sperre);
            g_spieler.clear();
            for (int i = 0; i < r.zahl; ++i) if (r.name[i][0]) g_spieler.push_back(r.name[i]);
            g_spielerZeit = jetzt;
        }
    }
    if (!items) return;
    itemZeit = jetzt;
    if (dran(Items, jetzt)) {
        static RohHabe r;
        r = {};
        if (gezaehlt(Items, habeSicher(spieler, r), jetzt)) {
            Habe h;
            for (int i = 0; i < 4; ++i) h.ruestung[i] = ding(r.ruestung[i]);
            h.hand = ding(r.hand);
            for (auto& d : r.inventar) if (d.anzahl) h.inventar.push_back(ding(d));
            std::lock_guard s(g_sperre);
            g_habe = std::move(h); g_habeZeit = jetzt;
        }
    }
    if (dran(Effekte, jetzt)) {
        RohEffekte r{};
        if (gezaehlt(Effekte, effekteSicher(spieler, r), jetzt)) {
            std::lock_guard s(g_sperre);
            g_effekte.clear();
            for (int i = 0; i < r.zahl; ++i) g_effekte.push_back({r.e[i].id, r.e[i].dauer, r.e[i].stufe});
            g_effekteZeit = jetzt;
        }
    }
}

namespace { bool frisch(ULONGLONG zeit) { return zeit && GetTickCount64() - zeit < 1000; } }
bool habe(Habe& aus) { wirf(Items); std::lock_guard s(g_sperre); if (!frisch(g_habeZeit)) return false; aus = g_habe; return true; }
bool effekte(std::vector<Effekt>& aus) { wirf(Effekte); std::lock_guard s(g_sperre); if (!frisch(g_effekteZeit)) return false; aus = g_effekte; return true; }
bool blick(Blick& aus) { wirf(Sicht); std::lock_guard s(g_sperre); if (!frisch(g_blickZeit)) return false; aus = g_blick; return true; }
bool ziel(Zielblock& aus) { wirf(Ziel); std::lock_guard s(g_sperre); if (!frisch(g_zielZeit) || !g_zielDa) return false; aus = g_ziel; return true; }
bool spieler(std::vector<std::string>& aus) { wirf(Liste); std::lock_guard s(g_sperre); if (!frisch(g_spielerZeit)) return false; aus = g_spieler; return true; }
bool karte(int x, int z, std::uint32_t* aus) {
    wirf(Karte);
    std::lock_guard s(g_sperre);
    if (g_karte.empty() || g_decke) return false;
    constexpr int h = kKarte / 2;
    std::memset(aus, 0, sizeof *aus * kKarte * kKarte);
    for (int sz = (z - h) >> 4; sz <= (z + h - 1) >> 4; ++sz) for (int sx = (x - h) >> 4; sx <= (x + h - 1) >> 4; ++sx) {
        const auto t = g_karte.find(schluessel(sx, sz));
        if (t == g_karte.end()) continue;
        const auto nord = g_karte.find(schluessel(sx, sz - 1));
        for (int i = 0; i < 256; ++i) {
            const int px = sx * 16 + (i & 15) - x + h, pz = sz * 16 + (i >> 4) - z + h;
            const std::uint32_t f = t->second.farbe[i];
            if (px < 0 || pz < 0 || px >= kKarte || pz >= kKarte || !f) continue;
            // Wie auf Minecrafts Karten: höher als der Nachbar im Norden = heller, tiefer = dunkler
            const int hier = t->second.hoehe[i], dort = i > 15 ? t->second.hoehe[i - 16] : nord != g_karte.end() ? nord->second.hoehe[i + 240] : hier;
            const std::uint32_t m = hier > dort ? 255 : hier < dort ? 180 : 220;
            aus[pz * kKarte + px] = 0xFF000000u | (f & 255) * m / 255 | (f >> 8 & 255) * m / 255 << 8 | (f >> 16 & 255) * m / 255 << 16;
        }
    }
    return true;
}
std::string stellen(Gruppe n) {
    char b[300] = "gefunden";
    if (n == Items) std::snprintf(b, sizeof b, "Fach 0x%X, Haltbarkeit 0x%X, Name +0x%X, Hand 0x%X, Inventar +0x%X +0x%X", g.fach, g.haltbarkeit, g.itemName, g.hand, g.inventar, g.behaelter);
    if (n == Sicht) std::snprintf(b, sizeof b, "Level +0x%X, Daten 0x%X, Name +0x%X, Grenzen +0x%X +0x%X", g.level, g.weltDaten, g.weltName, g.oben, g.unten);
    if (n == Karte) std::snprintf(b, sizeof b, "Stueck 0x%X, Tiefe +0x%X +0x%X, Hoehen +0x%X, geladen +0x%X ab %d, Block 0x%X, Ton +0x%X 0x%X, Art +0x%X, Farbe 0x%X", g.stueck, g.stueckDimension, g.tief, g.hoehen, g.geladen, g.geladenAb, g.block, g.tonFeld, g.tonPlatz, g.art, g.farbePlatz);
    if (n == Ziel) std::snprintf(b, sizeof b, "Level 0x%X, Treffer 0x%X +0x%X, Form +0x%X 0x%X, Name +0x%X, Kamera 0x%X +0x%X +0x%X", g.zielLevel, g.ziel, g.zielOrt, g.formArt, g.form, g.blockName, g.maler, g.malerSpieler, g.kamera);
    if (n == Liste) std::snprintf(b, sizeof b, "Spieler 0x%X", g.liste);
    return b;
}
void realmStelle(const std::vector<void**>& plaetze) {
    g_realmPlaetze = plaetze;
    if (plaetze.empty()) return;
    const Byte* f = static_cast<const Byte*>(*plaetze[0]);
    g_realmVerwaltung = zahl(f + signaturen::kRealmVerwaltung); g_realmWeg = zahl(f + signaturen::kRealmWeg); g_realmStand = f[signaturen::kRealmStand]; g_realmZahl = f[signaturen::kRealmZahl];
    if (g_realmVerwaltung <= 0 || g_realmVerwaltung > 0x8000 || g_realmWeg <= 0 || g_realmWeg > 0x4000) g_realmPlaetze.clear();
}
std::string diagnose() {
    std::lock_guard s(g_sperre);
    char b[300];
    const char* k[]{"", " (abgebrochen)"};
    std::snprintf(b, sizeof b, "Welt: Items %u-mal gelesen%s, Effekte %u-mal%s, Blick %u-mal%s, Karte %u-mal%s (%zu Stücke, Dimension %d), Ziel %u-mal%s, Spielerliste %u-mal%s", g_gelesen[Items].load(), k[g_kaputt[Items]],
                  g_gelesen[Effekte].load(), k[g_kaputt[Effekte]], g_gelesen[Sicht].load(), k[g_kaputt[Sicht]], g_gelesen[Karte].load(), k[g_kaputt[Karte]], g_karte.size(), g_blick.dimension,
                  g_gelesen[Ziel].load(), k[g_kaputt[Ziel]], g_gelesen[Liste].load(), k[g_kaputt[Liste]]);
    return b;
}

}  // namespace welt
