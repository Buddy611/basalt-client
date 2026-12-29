#include "welt.h"
#include "weltkarte.h"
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
    int maler, malerSpieler, kamera, zielLevel, ziel, zielOrt, formArt, form, teile, blockName, liste, beetBits, beetListe;
    int wertFeld, rechte, artLevel, artPlatz;
    void *schaden, *farbeFest, *ton;
    const void *beetRichtung, *beetAnzahl;  // hier steht die Nummer des jeweiligen Zustands
} g;
std::string g_fehler[kGruppen]{"not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet", "not searched yet"};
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
constexpr unsigned kKastenTeil = 0xBAC1B3CF, kMerkmalTeil = 0xC67426F3, kArtTeil = 0x4F6BA419, kWerteTeil = 0xFD3B0613, kModusTeil = 0x88D3EDDF, kOrtTeil = 0xAF993816, kEntferntTeil = 0x4434E84F, kWegTeil = 0xE88B4C85;
static_assert(kKastenTeil == kennzahl("AABBShapeComponent") && kMerkmalTeil == kennzahl("ActorDataFlagComponent") && kArtTeil == kennzahl("ActorTypeComponent") && kWerteTeil == kennzahl("AttributesComponent") && kModusTeil == kennzahl("ActorGameTypeComponent") && kOrtTeil == kennzahl("DimensionTypeComponent") && kEntferntTeil == kennzahl("ActorRemovedFlagComponent") && kWegTeil == kennzahl("ActorIsBeingDestroyedFlagComponent"));
constexpr unsigned kNummerTeil = 0x18F957AF, kRechteTeil = 0x68B75D48;
static_assert(kNummerTeil == kennzahl("ActorUniqueIDComponent") && kRechteTeil == kennzahl("AbilitiesComponent"));
constexpr unsigned kDrehTeil = 0x75DF36B7, kKopfTeil = 0xBABE7211;
static_assert(kDrehTeil == kennzahl("ActorRotationComponent") && kKopfTeil == kennzahl("ActorHeadRotationComponent"));
constexpr unsigned kNameTeil = 0xDEB6534F;
static_assert(kNameTeil == kennzahl("ActorDefinitionIdentifierComponent"));
constexpr int kNameGroesse = 0xB8;  // im Programmcode von 1.26.71.1 an 16 Stellen nachgesehen
constexpr int kEffektGroesse = 0xA8;

// ---------- Rohdaten: nur einfache Werte, damit __try erlaubt ist ----------
struct RohDing { char name[64]; int anzahl, schaden, hoechstens; };
struct RohHabe { RohDing ruestung[4], hand, inventar[37]; };  // 36 = zweite Hand
struct RohEffekt { int id, dauer, stufe; };
struct RohEffekte { int zahl; RohEffekt e[40]; };
struct RohBlick { bool da; float fuss[3], drehung, neigung; int oben, unten; char welt[96]; };
constexpr int kTeileMax = 12, kDavorMax = 160;
struct RohZiel { bool da; int ort[3], seite, teile; float umriss[6], teil[kTeileMax][6]; char name[64]; };
constexpr int kSpielerMax = 200;
struct RohListe { int zahl; char name[kSpielerMax][40]; long long nr[kSpielerMax]; };
struct RohRollen { int zahl; long long selbst, nr[kSpielerMax]; unsigned char rolle[kSpielerMax]; };
constexpr int kKaestenMax = 64;
struct RohKasten { unsigned id; float u[6], weit; bool eigen, lebt, mensch; float leben, hoechstens; bool mitBlick; float gier, neigung; Sorte sorte; };
struct RohKaesten { int zahl, entfernt, fremd, unecht; bool trifft; RohKasten k[kKaestenMax]; };
struct RohName { char art[64]; long long nr; };
struct RohWerte { bool hunger, saettigung; float wert[2]; int art; };
struct RohStueck { bool da; std::uint32_t farbe[256]; short hoehe[256]; };

// Alle Bestandteile einer Sorte liegen zusammen in einem Topf
const void* topfVon(const void* spieler, unsigned kenn) {
    const void* ablage = lesen<void*>(spieler, 0x10);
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
    return eintrag ? lesen<void*>(eintrag, 0x10) : nullptr;
}
// Stelle eines Wesens im Topf, -1 = nicht darin. Reine Markierungen haben keinen Inhalt, dort zählt nur das
int stelleIm(const void* topf, unsigned id) {
    if (!topf) return -1;
    const Byte *seiten = lesen<const Byte*>(topf, 8), *seitenEnde = lesen<const Byte*>(topf, 0x10);
    const unsigned nr = id & 0x3FFFF;
    if (nr >> 11 >= static_cast<size_t>(seitenEnde - seiten) / 8) return -1;
    const void* seite = lesen<void*>(seiten + 8ull * (nr >> 11), 0);
    if (!seite) return -1;
    const unsigned platz = lesen<unsigned>(seite, static_cast<int>(nr & 0x7FF) * 4);
    if (((id & 0xFFFC0000) ^ platz) > 0x3FFFE) return -1;
    return static_cast<int>(platz & 0x3FFFF);
}
const Byte* imTopf(const void* topf, unsigned id, int groesse) {
    const int stelle = stelleIm(topf, id);
    if (stelle < 0) return nullptr;
    const Byte* inhalt = lesen<const Byte*>(lesen<const Byte*>(topf, 0x50) + 8ull * (stelle >> 7), 0);
    return inhalt ? inhalt + static_cast<size_t>(stelle & 0x7F) * static_cast<size_t>(groesse) : nullptr;
}
const Byte* teilVon(const void* spieler, unsigned kenn, int groesse) { return imTopf(topfVon(spieler, kenn), lesen<unsigned>(spieler, 0x18), groesse); }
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
// Alle Teile des Blocks, zugeschnitten auf seinen Umriss (Zäune sind zum Anstoßen höher als sie aussehen). 0 = keine oder nicht lesbar
__declspec(guard(nocf)) int teileRoh(void* b, const int (&ort)[3], const float (&u)[6], float (*aus)[6], int hoechstens) {
    if (!g.teile) return 0;
    const void* block = lesen<const void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.block)(b, ort);
    void* art = block ? lesen<void*>(block, g.formArt) : nullptr;
    if (!art) return 0;
    // Liste wie std::vector des Spiels. Der Platz reicht für jeden Block, wachsen darf sie nie, denn der Speicher gehört uns
    static float platz[1024][6];
    struct { float *von, *bis, *ende; } liste{platz[0], platz[0], platz[1023]};
    static constexpr float kAlles[6]{-1e9f, -1e9f, -1e9f, 1e9f, 1e9f, 1e9f};
    lesen<void(__fastcall*)(void*, const void*, void*, const int*, const float*, void*)>(lesen<void*>(art, 0), g.teile)(art, block, b, ort, kAlles, &liste);
    const auto n = (liste.bis - liste.von) / 6;
    if (liste.von != platz[0] || n < 0 || n > 1000) return 0;
    int zahl = 0;
    for (int i = 0; i < n; ++i) {
        float k[6];
        bool gut = true;
        for (int a = 0; a < 3; ++a) { k[a] = std::max(platz[i][a], u[a]); k[a + 3] = std::min(platz[i][a + 3], u[a + 3]); gut = gut && k[a + 3] - k[a] > .001f; }
        if (!gut) continue;
        if (zahl == hoechstens) return 0;
        std::memcpy(aus[zahl++], k, sizeof k);
    }
    return zahl;
}
// Zustand eines Blocks, z. B. die Richtung. Die Blockart führt einen sortierten Baum: Nummer des Zustands -> welche Bits. -1 = hat er nicht
int zustandRoh(const void* block, const void* art, unsigned long long nr) {
    const void *kopf = lesen<void*>(art, g.beetListe), *k = lesen<void*>(kopf, 8);
    for (int i = 0; i < 64 && !lesen<Byte>(k, 0x19); ++i) {
        const auto n = lesen<unsigned long long>(k, 0x20);
        if (n == nr) {
            const int bits = lesen<int>(k, 0x2C), ende = lesen<int>(k, 0x30);
            if (bits < 1 || bits > 16 || ende - bits + 1 < 0 || ende > 15) return -1;
            return lesen<unsigned short>(block, g.beetBits) >> (ende - bits + 1) & ((1 << bits) - 1);
        }
        k = lesen<void*>(k, n < nr ? 0x10 : 0);
    }
    return -1;
}
// Blütenbeet: je platziertem Teil ein Viertel des Blocks, gleiche Reihenfolge und Drehung wie in Minecrafts Zeichner. 0 = keins oder nicht lesbar
int beetRoh(void* b, const int (&ort)[3], const char* name, const float (&u)[6], float (*aus)[6]) {
    if (!g.beetAnzahl || !(std::strstr(name, "pink_petals") || std::strstr(name, "wildflowers") || std::strstr(name, "leaf_litter"))) return 0;
    const void* block = lesen<const void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.block)(b, ort);
    const void* art = block ? lesen<void*>(block, g.formArt) : nullptr;
    if (!art) return 0;
    const int mehr = zustandRoh(block, art, lesen<unsigned long long>(g.beetAnzahl, 0)), richtung = zustandRoh(block, art, lesen<unsigned long long>(g.beetRichtung, 0));
    if (mehr < 0 || richtung < 0 || richtung > 3) return 0;
    static constexpr int kEcke[4][2]{{-1, -1}, {-1, 1}, {1, 1}, {1, -1}};
    const int zahl = std::min(mehr, 3) + 1;
    for (int i = 0; i < zahl; ++i) {
        int x = kEcke[i][0], z = kEcke[i][1];
        for (int d = richtung + 2; d % 4; --d) { const int alt = x; x = -z; z = alt; }  // Richtung 2 = ungedreht
        aus[i][0] = static_cast<float>(ort[0]) + (x < 0 ? 0.f : .5f); aus[i][1] = u[1]; aus[i][2] = static_cast<float>(ort[2]) + (z < 0 ? 0.f : .5f);
        aus[i][3] = aus[i][0] + .5f; aus[i][4] = u[4]; aus[i][5] = aus[i][2] + .5f;
    }
    return zahl;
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
    if ((r.teile = beetRoh(b, r.ort, r.name, r.umriss, r.teil)) > 0) { r.da = true; return; }
    r.teile = teileRoh(b, r.ort, r.umriss, r.teil, kTeileMax);
    float alle[6]{1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f};
    for (int i = 0; i < r.teile; ++i) for (int a = 0; a < 3; ++a) { alle[a] = std::min(alle[a], r.teil[i][a]); alle[a + 3] = std::max(alle[a + 3], r.teil[i][a + 3]); }
    bool passt = r.teile > 1;
    for (int i = 0; i < 6; ++i) passt = passt && std::abs(alle[i] - r.umriss[i]) < .07f;
    if (!passt) { r.teile = 1; std::memcpy(r.teil[0], r.umriss, sizeof r.umriss); }  // z. B. Gras und Fackeln: nichts zum Anstoßen, dann gilt der Umriss
    r.da = true;
}
// Nummern der Arten. 0x400000 und 0x800000 tragen Geschosse und Pfeile zusätzlich, das fängt auch neue
Sorte sorteVon(int art) {
    const int n = art & 0xFF;
    if (n == 64) return Sorte::Item;
    if (n == 69) return Sorte::Erfahrung;
    static constexpr int kGeschosse[]{68, 70, 72, 73, 76, 77, 79, 80, 81, 82, 85, 86, 87, 89, 91, 94, 101, 102, 141, 143};
    return art & 0xC00000 || std::find(std::begin(kGeschosse), std::end(kGeschosse), n) != std::end(kGeschosse) ? Sorte::Geschoss : Sorte::Rest;
}
// Alle Wesen in der Nähe: ihre Kästen liegen in einem Topf hintereinander
void kaestenRoh(void* klient, void* spieler, const spiel::Wege& w, const float (&auge)[3], float weite, bool alle, bool eigene, RohKaesten& r) {
    const void* topf = topfVon(spieler, kKastenTeil);
    const unsigned selbst = lesen<unsigned>(spieler, 0x18);
    const Byte* eigen = imTopf(topf, selbst, 32);
    if (!eigen || eigen != lesen<const Byte*>(spieler, w.koerper)) RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);  // der eigene Kasten ist schon bekannt. Anders gebaut als erwartet: nichts anzeigen
    const void *merkmale = topfVon(spieler, kMerkmalTeil), *arten = topfVon(spieler, kArtTeil);
    const void *orte = topfVon(spieler, kOrtTeil), *entfernt = topfVon(spieler, kEntferntTeil), *wird = topfVon(spieler, kWegTeil);
    const Byte* hier = imTopf(orte, selbst, 4);
    // Blickrichtung: nur, wenn die Daten beim eigenen Spieler dort liegen, wo sie schon bekannt sind. Sonst fehlt nur sie
    const void *dreh = topfVon(spieler, kDrehTeil), *koepfe = topfVon(spieler, kKopfTeil);
    const Byte *meine = imTopf(dreh, selbst, 16), *meinKopf = imTopf(koepfe, selbst, 8);
    if (!meine || meine != lesen<const Byte*>(spieler, w.drehung)) dreh = nullptr;
    if (!dreh || !meinKopf || !(std::abs(std::remainder(lesen<float>(meinKopf, 0) - lesen<float>(meine, 4), 360.f)) < 45)) koepfe = nullptr;
    const unsigned *nr = lesen<const unsigned*>(topf, 0x20), *ende = lesen<const unsigned*>(topf, 0x28);
    const Byte* const* seiten = lesen<const Byte* const*>(topf, 0x50);
    const size_t zahl = ende > nr && ende - nr < 8192 ? static_cast<size_t>(ende - nr) : 0;
    for (size_t i = 0; i < zahl; ++i) {
        const unsigned id = nr[i];
        if ((id == selbst && !eigene) || (id & 0x3FFFF) == 0x3FFFF) continue;  // leerer Platz
        RohKasten k{id, {}, 0, id == selbst, false, false, -1, 0};
        std::memcpy(k.u, seiten[i >> 7] + (i & 0x7F) * 32, sizeof k.u);
        bool gut = true;
        for (int a = 0; a < 3; ++a) {
            const float d = (k.u[a] + k.u[a + 3]) / 2 - auge[a], gross = k.u[a + 3] - k.u[a];
            gut = gut && gross > .01f && gross < 40 && std::abs(d) < weite;
            k.weit += d * d;
        }
        if (!gut || k.weit > weite * weite) continue;
        // Minecraft hebt Wesen noch auf, die schon weg sind oder in einer anderen Dimension stehen
        if (stelleIm(entfernt, id) >= 0 || stelleIm(wird, id) >= 0) { ++r.entfernt; continue; }
        const Byte* ort = hier ? imTopf(orte, id, 4) : nullptr;
        if (ort && lesen<int>(ort, 0) != lesen<int>(hier, 0)) { ++r.fremd; continue; }
        const Byte *m = imTopf(merkmale, id, 24), *art = imTopf(arten, id, 4);
        const int nummer = art ? lesen<int>(art, 0) & 0xFF : 0;
        if (!m || !art || nummer == 93 || nummer == 95) { ++r.unecht; continue; }  // kein richtiges Wesen. 93 Blitz, 95 Wolke eines Tranks
        if (lesen<unsigned>(m, 0) & 1u << 5) continue;  // unsichtbar
        if (!alle && !(lesen<int>(art, 0) & 0x100)) continue;  // 0x100 = Mobs und Spieler
        k.lebt = (lesen<int>(art, 0) & 0x100) != 0; k.mensch = k.lebt && nummer == 63; k.sorte = sorteVon(lesen<int>(art, 0));
        if (const Byte* d = k.lebt ? imTopf(dreh, id, 16) : nullptr) {
            k.neigung = lesen<float>(d, 0); k.gier = lesen<float>(d, 4);
            if (const Byte* ko = k.mensch ? nullptr : imTopf(koepfe, id, 8)) if (const float kg = lesen<float>(ko, 0); std::abs(std::remainder(kg - k.gier, 360.f)) < 100) k.gier = kg;  // Mobs drehen den Kopf unabhängig vom Körper
            k.mitBlick = std::abs(k.neigung) < 91 && std::abs(k.gier) < 1e5f;
        }
        if (r.zahl < kKaestenMax) { r.k[r.zahl++] = k; continue; }
        int weg = 0;
        for (int j = 1; j < kKaestenMax; ++j) if (r.k[j].weit > r.k[weg].weit) weg = j;
        if (k.weit < r.k[weg].weit) r.k[weg] = k;
    }
    void* level = ruf(klient, g.zielLevel);
    const void* t = level ? ruf(level, g.ziel) : nullptr;
    r.trifft = t && lesen<int>(t, g.zielOrt - 8) == 1;  // 1 = Wesen in Schlagweite
}
// Von Block zu Block auf der Linie: steht etwas Undurchsichtiges dazwischen?
void freiRoh(void* spieler, const spiel::Wege& w, const float (&von)[3], const float (&bis)[3], bool& frei) {
    void* b = weltVon(spieler, w);
    frei = true;
    if (!b) return;
    int ort[3], ziel[3], schritt[3];
    float naechst[3], je[3];
    for (int i = 0; i < 3; ++i) {
        const float d = bis[i] - von[i];
        ort[i] = static_cast<int>(std::floor(von[i])); ziel[i] = static_cast<int>(std::floor(bis[i])); schritt[i] = d < 0 ? -1 : 1;
        je[i] = std::abs(d) < 1e-6f ? 1e9f : 1 / std::abs(d);
        naechst[i] = std::abs(d) < 1e-6f ? 1e9f : (d < 0 ? von[i] - static_cast<float>(ort[i]) : static_cast<float>(ort[i]) + 1 - von[i]) * je[i];
    }
    for (int n = 0; n < 220; ++n) {
        const int a = naechst[0] < naechst[1] ? naechst[0] < naechst[2] ? 0 : 2 : naechst[1] < naechst[2] ? 1 : 2;
        if (naechst[a] >= 1) return;
        ort[a] += schritt[a]; naechst[a] += je[a];
        if (ort[0] == ziel[0] && ort[1] == ziel[1] && ort[2] == ziel[2]) return;
        float u[6]{};
        char name[64]{};
        if (formRoh(b, ort, u, name) && verdeckt(u, ort, name)) { frei = false; return; }
    }
}
// Hunger und Sättigung. Minecraft merkt sich zu jedem Wert die Prüfzahl seines Namens
void werteRoh(void* spieler, RohWerte& r) {
    if (const Byte* m = teilVon(spieler, kModusTeil, 4)) r.art = lesen<int>(m, 0);
    if (void* level = r.art == 5 && g.artPlatz ? lesen<void*>(spieler, g.artLevel) : nullptr) r.art = static_cast<int>(reinterpret_cast<intptr_t>(ruf(level, g.artPlatz)));  // 5 = Standard der Welt
    const Byte* t = teilVon(spieler, kWerteTeil, 80);
    if (!t) return;
    const Byte *e = lesen<const Byte*>(t, 0x18), *ende = lesen<const Byte*>(t, 0x20);
    for (int i = 0; e && e < ende && i < 100; ++i, e += 0x88) {
        const void* a = lesen<void*>(e, 8);
        const auto name = a ? lesen<unsigned long long>(a, 8) : 0;
        if (name == 0x3C90C06ED4382C12u) { r.hunger = true; r.wert[0] = lesen<float>(e, g.wertFeld); }       // minecraft:player.hunger
        if (name == 0x5185ACC9F6E9A50Bu) { r.saettigung = true; r.wert[1] = lesen<float>(e, g.wertFeld); }  // minecraft:player.saturation
    }
}
// Leben der gefundenen Wesen. Dieselbe Liste wie oben, der Höchstwert steht vor dem jetzigen
void lebenRoh(void* spieler, RohKaesten& r) {
    const void* topf = topfVon(spieler, kWerteTeil);
    for (int n = 0; topf && n < r.zahl; ++n) {
        const Byte* t = r.k[n].lebt ? imTopf(topf, r.k[n].id, 80) : nullptr;
        if (!t) continue;
        const Byte *e = lesen<const Byte*>(t, 0x18), *ende = lesen<const Byte*>(t, 0x20);
        for (int i = 0; e && e < ende && i < 100; ++i, e += 0x88) {
            const void* a = lesen<void*>(e, 8);
            if (!a || lesen<unsigned long long>(a, 8) != 0xB1A77EE7B920668Eu) continue;  // minecraft:health
            const float jetzt = lesen<float>(e, g.wertFeld), hoch = lesen<float>(e, g.wertFeld - 4);
            if (jetzt >= 0 && jetzt < 100000) { r.k[n].leben = jetzt; r.k[n].hoechstens = hoch >= jetzt && hoch < 100000 ? hoch : 0; }
            break;
        }
    }
}
// Art eines Wesens als Text. Wo er im Bestandteil steht, zeigt der Spieler selbst: dort steht „minecraft“, gleich danach „player“
void nameRoh(void* spieler, unsigned id, RohName& r) {
    static int feld = -1;
    const void* topf = topfVon(spieler, kNameTeil);
    if (feld < 0) {
        const Byte* ich = imTopf(topf, lesen<unsigned>(spieler, 0x18), kNameGroesse);
        for (int a = 0; ich && a + 64 <= kNameGroesse; a += 8) if (lesen<size_t>(ich, a + 16) == 9 && lesen<size_t>(ich, a + 24) == 15 && !std::memcmp(ich + a, "minecraft", 9)) { feld = a; break; }
        if (feld < 0) return;
    }
    if (const Byte* t = imTopf(topf, id, kNameGroesse)) textRoh(t + feld + 32, r.art, sizeof r.art);
    if (const Byte* n = imTopf(topfVon(spieler, kNummerTeil), id, 8)) r.nr = lesen<long long>(n, 0);
}
// Rolle jedes geladenen Spielers mit seiner eindeutigen Nummer. Dieselbe Nummer steht in der Spielerliste
void rollenRoh(void* spieler, RohRollen& r) {
    const void *rechte = topfVon(spieler, kRechteTeil), *nummern = topfVon(spieler, kNummerTeil);
    const Byte* ich = imTopf(nummern, lesen<unsigned>(spieler, 0x18), 8);
    if (!ich) return;
    r.selbst = lesen<long long>(ich, 0);
    if (!rechte) return;
    const unsigned *id = lesen<const unsigned*>(rechte, 0x20), *ende = lesen<const unsigned*>(rechte, 0x28);
    for (int i = 0; id && id < ende && i < 2000 && r.zahl < kSpielerMax; ++i, ++id) {
        const Byte *a = imTopf(rechte, *id, g.rechte), *n = imTopf(nummern, *id, 8);
        if (!a || !n || a[1] > 3) continue;
        r.nr[r.zahl] = lesen<long long>(n, 0); r.rolle[r.zahl++] = a[1];
    }
}
void listeRoh(void* spieler, RohListe& r) {
    void* level = lesen<void*>(spieler, g.level);
    const void* liste = level ? ruf(level, g.liste) : nullptr;
    const void* kopf = liste ? lesen<void*>(liste, 8) : nullptr;
    if (!kopf) return;
    const size_t zahl = lesen<size_t>(liste, 0x10);
    for (const void* k = lesen<void*>(kopf, 0); k && k != kopf && r.zahl < kSpielerMax && static_cast<size_t>(r.zahl) < zahl; k = lesen<void*>(k, 0)) { r.nr[r.zahl] = lesen<long long>(k, 0x20); textRoh(static_cast<const Byte*>(k) + 0x38, r.name[r.zahl++], sizeof r.name[0]); }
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
constexpr int kOberflaeche = -100000;
constexpr short kWand = 32000;  // statt der Höhe: auf Kopfhöhe steht ein Block
// Ein Stück der Oberfläche: je Spalte der höchste Block, der auf einer Karte zu sehen wäre. Mit Ebene: unter Dächern erst ab Kopfhöhe
__declspec(guard(nocf)) void stueckRoh(void* spieler, const spiel::Wege& w, int sx, int sz, int ebene, RohStueck& r) {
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
        const bool drunter = ebene != kOberflaeche && ebene + 1 < ort[1];
        if (drunter) ort[1] = ebene + 1;
        for (int n = 0; n < (drunter ? 20 : 6) && ort[1] >= unten; ++n, --ort[1]) {
            if (const void* k = block(b, ort)) farbeVon(b, k, ort, t);
            if (sichtbar(t)) break;
        }
        r.farbe[i] = !sichtbar(t) ? 0 : achtBit(t.r) | achtBit(t.g) << 8 | achtBit(t.b) << 16 | 0xFF000000u;
        r.hoehe[i] = drunter && ort[1] == ebene + 1 && sichtbar(t) ? kWand : static_cast<short>(ort[1]);
    }
    r.da = true;
}

// Steht der Spieler unter freiem Himmel? Laub, Stämme und Ranken über ihm zählen nicht als Dach
__declspec(guard(nocf)) void freiOben(void* spieler, const spiel::Wege& w, int x, int fuss, int z, bool& frei) {
    frei = false;
    void* b = weltVon(spieler, w);
    if (!b) return;
    int ort[3]{x, 0, z};
    const void* s = lesen<void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.stueck)(b, ort);
    if (!s || lesen<unsigned char>(s, g.geladen) < g.geladenAb) return;
    const auto block = lesen<const void*(__fastcall*)(void*, const int*)>(lesen<void*>(b, 0), g.block);
    ort[1] = lesen<short>(lesen<void*>(s, g.stueckDimension), g.tief) + lesen<short>(s, g.hoehen + ((z & 15) * 16 + (x & 15)) * 2);
    for (int n = 0; n < 60 && ort[1] > fuss + 1; ++n, --ort[1]) {
        const void* k = block(b, ort);
        if (!k) continue;
        Ton t{};
        farbeVon(b, k, ort, t);
        if (!sichtbar(t)) continue;
        char name[64]{};
        if (g.blockName) if (const void* art = lesen<void*>(k, g.formArt)) kennung(static_cast<const Byte*>(art) + g.blockName, name);
        if (!std::strstr(name, "leaves") && !std::strstr(name, "_log") && !std::strstr(name, "vine")) return;
    }
    frei = ort[1] <= fuss + 1;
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
SICHER(Items, dingSicher, (const void* s, RohDing& r), dingRoh(s, r))
SICHER(Effekte, effekteSicher, (void* s, RohEffekte& r), effekteRoh(s, r))
SICHER(Sicht, blickSicher, (void* s, const spiel::Wege& w, bool m, RohBlick& r), blickRoh(s, w, m, r))
SICHER(Karte, stueckSicher, (void* s, const spiel::Wege& w, int x, int z, int ebene, RohStueck& r), stueckRoh(s, w, x, z, ebene, r))
SICHER(Karte, freiObenSicher, (void* s, const spiel::Wege& w, int x, int y, int z, bool& f), freiOben(s, w, x, y, z, f))
SICHER(Wesen, kaestenSicher, (void* klient, void* s, const spiel::Wege& w, const float (&auge)[3], float weite, bool alle, bool eigene, RohKaesten& r), kaestenRoh(klient, s, w, auge, weite, alle, eigene, r))
SICHER(Wesen, freiSicher, (void* s, const spiel::Wege& w, const float (&von)[3], const float (&bis)[3], bool& frei), freiRoh(s, w, von, bis, frei))
SICHER(Leben, lebenSicher, (void* s, RohKaesten& r), lebenRoh(s, r))
SICHER(Name, nameSicher, (void* s, unsigned id, RohName& r), nameRoh(s, id, r))
SICHER(Rolle, rollenSicher, (void* s, RohRollen& r), rollenRoh(s, r))
SICHER(Werte, werteSicher, (void* s, RohWerte& r), werteRoh(s, r))
#undef SICHER

// ---------- Gelesene Werte ----------
std::mutex g_sperre;
Habe g_habe; ULONGLONG g_habeZeit = 0;
std::vector<Effekt> g_effekte; ULONGLONG g_effekteZeit = 0;
Blick g_blick; ULONGLONG g_blickZeit = 0;
Zielblock g_ziel; ULONGLONG g_zielZeit = 0; bool g_zielDa = false;
std::vector<Mitspieler> g_spieler; ULONGLONG g_spielerZeit = 0;
std::vector<Kasten> g_kaesten; ULONGLONG g_kaestenZeit = 0;
std::atomic<int> g_kaestenWeite{32}; std::atomic<bool> g_kaestenAlle{true}, g_kaestenEigen{false};
std::atomic<int> g_aussortiert[3];  // höchste Zahl auf einmal: entfernt, andere Dimension, kein richtiges Wesen
Nahrung g_nahrung; ULONGLONG g_nahrungZeit = 0;
bool g_decke = false;
struct Stueck { std::uint32_t farbe[256]; short hoehe[256]; ULONGLONG zeit; };
struct Ebene : Stueck { int y; };
std::unordered_map<long long, Stueck> g_karte;
std::unordered_map<long long, Ebene> g_ebenen;
std::atomic<ULONGLONG> g_ebeneBis{0}; std::atomic<int> g_ebeneVersatz{0}, g_ebeneY{0}, g_festY{0};
std::atomic<ULONGLONG> g_festBis{0};    // solange gilt die Höhe der Weltkarte
std::atomic<bool> g_draussen{false};   // unter freiem Himmel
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
struct Gleit { float alt[3]{}, neu[3]{}; double zeit = 0; };
void gleiten(Gleit& stand, float (&p)[3]) {
    auto& [alt, neu, zeit] = stand;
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

// Kästen aller Wesen, die man sieht. Ob ein Block davor steht, wird je Wesen zehnmal in der Sekunde geprüft
float strahlTrifft(const float (&o)[3], const float (&d)[3], const float (&u)[6], float luft) {  // Entfernung, < 0 = vorbei
    float von = 0, bis = 1e9f;
    for (int i = 0; i < 3; ++i) {
        const float a = u[i] - luft - o[i], b = u[i + 3] + luft - o[i];
        if (std::abs(d[i]) < 1e-6f) { if (a > 0 || b < 0) return -1; continue; }
        von = std::max(von, std::min(a / d[i], b / d[i])); bis = std::min(bis, std::max(a / d[i], b / d[i]));
    }
    return von <= bis ? von : -1;
}
void kaestenLesen(void* klient, void* spieler, const spiel::Wege& w, ULONGLONG jetzt) {
    struct Merke { Gleit g; ULONGLONG gesehen = 0, geprueft = 0; bool frei = false, name = true; float gier = 0, neigung = 0; };
    static std::unordered_map<unsigned, Merke> merke;
    static RohKaesten r;
    if (g_blickZeit != jetzt) return;
    r.zahl = r.entfernt = r.fremd = r.unecht = 0; r.trifft = false;
    const float auge[3]{g_blick.x, g_blick.y, g_blick.z};  // diese Werte schreibt nur dieser Faden
    if (!gezaehlt(Wesen, kaestenSicher(klient, spieler, w, auge, static_cast<float>(g_kaestenWeite), g_kaestenAlle, g_kaestenEigen, r), jetzt)) return;
    for (int i = 0; const int n : {r.entfernt, r.fremd, r.unecht}) { if (n > g_aussortiert[i]) g_aussortiert[i] = n; ++i; }
    if (dran(Leben, jetzt)) gezaehlt(Leben, lebenSicher(spieler, r), jetzt);
    std::vector<Kasten> neu;
    for (int i = 0; i < r.zahl; ++i) {
        auto& k = r.k[i];
        auto& m = merke[k.id];
        float p[3], gross[3];
        for (int a = 0; a < 3; ++a) { p[a] = k.u[a]; gross[a] = k.u[a + 3] - k.u[a]; }
        const bool frisch2 = jetzt - m.gesehen > 500;
        const float zug = frisch2 || k.eigen ? 1 : std::min(1.f, static_cast<float>(jetzt - m.gesehen) * .02f);  // Drehung kommt nur 20-mal je Sekunde
        m.gier += std::remainder(k.gier - m.gier, 360.f) * zug; m.neigung += (k.neigung - m.neigung) * zug;
        if (frisch2) { std::memcpy(m.g.alt, p, sizeof p); std::memcpy(m.g.neu, p, sizeof p); m.g.zeit = 0; }
        m.gesehen = jetzt;
        gleiten(m.g, p);
        for (int a = 0; a < 3; ++a) { k.u[a] = p[a]; k.u[a + 3] = p[a] + gross[a]; }
        if (k.eigen) {
            m.frei = true;
            if (jetzt - m.geprueft >= 50) {  // Name über dem Kopf. Steckt er in der Decke, zählt der Kopf selbst
                m.geprueft = jetzt;
                const float mx = p[0] + gross[0] / 2, mz = p[2] + gross[2] / 2, oben = k.u[4];
                const float kopf[3]{mx, oben - .2f, mz}, name[3]{mx, oben + .5f, mz}, darueber[3]{mx, oben + 1.5f, mz};
                bool luft = false, frei = false;
                if (!gezaehlt(Wesen, freiSicher(spieler, w, kopf, darueber, luft) && freiSicher(spieler, w, g_blick.kamera, luft ? name : kopf, frei), jetzt)) return;
                m.name = frei;
            }
        } else if (jetzt - m.geprueft >= 100) {
            m.geprueft = jetzt; m.frei = false;
            static constexpr float kPunkt[7][3]{{.5f, .5f, .5f}, {.5f, .95f, .5f}, {.5f, .1f, .5f}, {.05f, .8f, .05f}, {.95f, .8f, .95f}, {.05f, .8f, .95f}, {.95f, .8f, .05f}};
            for (auto& f : kPunkt) {
                float bis[3];
                for (int a = 0; a < 3; ++a) bis[a] = k.u[a] + gross[a] * f[a];
                bool frei = false;
                if (!gezaehlt(Wesen, freiSicher(spieler, w, g_blick.kamera, bis, frei), jetzt)) return;
                if (frei) { m.frei = true; break; }
            }
        }
        Kasten n;
        n.sorte = k.sorte; n.verdeckt = !m.frei; n.mitBlick = k.mitBlick; n.gier = m.gier; n.neigung = m.neigung;
        std::memcpy(n.ecken, k.u, sizeof n.ecken);
        n.eigen = k.eigen; n.lebt = k.lebt; n.mensch = k.mensch; n.weit = std::sqrt(k.weit); n.leben = k.leben; n.hoechstens = k.hoechstens; n.id = k.id; n.nameFrei = m.name;
        neu.push_back(n);
    }
    if (merke.size() > 400) std::erase_if(merke, [&](const auto& e) { return jetzt - e.second.gesehen > 1000; });
    if (r.trifft) {  // Minecraft sagt, dass es eines trifft. Welches: das vorderste auf der Blicklinie
        const float t = g_blick.drehung * .0174533f, n = g_blick.neigung * .0174533f, d[3]{-std::sin(t) * std::cos(n), -std::sin(n), std::cos(t) * std::cos(n)};
        Kasten* wer = nullptr;
        for (float luft : {.05f, .4f}) {
            float best = 1e9f;
            for (auto& k : neu) if (const float e = k.eigen || k.verdeckt ? -1 : strahlTrifft(auge, d, k.ecken, luft); e >= 0 && e < best) { best = e; wer = &k; }
            if (wer) break;
        }
        if (wer) {
            wer->trifft = true;
            RohName a{};
            if (dran(Name, jetzt) && gezaehlt(Name, nameSicher(spieler, wer->id, a), jetzt)) { wer->art = a.art; wer->nr = a.nr; }
        }
    }
    std::lock_guard s(g_sperre);
    g_kaesten = std::move(neu); g_kaestenZeit = jetzt;
}

// Farben eines Stücks wie auf Minecrafts Karten: höher als der Nachbar im Norden = heller, tiefer = dunkler
void backen(const Stueck& t, const Stueck* nord, std::uint32_t (&aus)[256]) {
    for (int i = 0; i < 256; ++i) {
        const std::uint32_t f = t.farbe[i];
        const int hier = t.hoehe[i], neben = i > 15 ? t.hoehe[i - 16] : nord ? nord->hoehe[i + 240] : hier, dort = neben == kWand ? hier : neben;
        const std::uint32_t m = hier == kWand ? 80 : hier > dort ? 255 : hier < dort ? 180 : 220;
        aus[i] = f ? 0xFF000000u | (f & 255) * m / 255 | (f >> 8 & 255) * m / 255 << 8 | (f >> 16 & 255) * m / 255 << 16 : 0;
    }
}
const Stueck* stueckBei(int x, int z) { const auto t = g_karte.find(schluessel(x, z)); return t == g_karte.end() ? nullptr : &t->second; }
constexpr int kRadius = 8;  // Stücke um den Spieler
// Nächstes Stück: erst fehlende von innen nach außen, dann die ältesten. Was noch nicht geladen ist, wird höchstens jede Sekunde wieder gefragt
template <class Karten, class Fehlt>
bool naechstes(const Karten& karten, const std::unordered_map<long long, ULONGLONG>& gefragt, int radius, ULONGLONG jetzt, int& bx, int& bz, Fehlt&& fehlt) {
    const int mx = static_cast<int>(std::floor(g_blick.x)) >> 4, mz = static_cast<int>(std::floor(g_blick.z)) >> 4;
    double best = 1e18;
    for (int z = -radius; z <= radius; ++z) for (int x = -radius; x <= radius; ++x) {
        const int q = x * x + z * z;
        if (q > radius * radius + 4) continue;
        const long long k = schluessel(mx + x, mz + z);
        const auto f = gefragt.find(k);
        if (f != gefragt.end() && jetzt - f->second < 1000) continue;
        const auto da = karten.find(k);
        double wert = q;
        if (da != karten.end() && !fehlt(da->second)) {
            const double alter = static_cast<double>(jetzt - da->second.zeit) / 1000;
            if (alter < (q < 5 ? 2 : 15)) continue;
            wert = 1000 + q - alter;
        }
        if (wert < best) { best = wert; bx = mx + x; bz = mz + z; }
    }
    return best < 1e17;
}
template <class Karten> void aufraeumen(Karten& karten, size_t mehrAls) {
    const int mx = static_cast<int>(std::floor(g_blick.x)) >> 4, mz = static_cast<int>(std::floor(g_blick.z)) >> 4;
    if (karten.size() > mehrAls) std::erase_if(karten, [&](const auto& e) { const int x = static_cast<int>(e.first >> 32), z = static_cast<int>(static_cast<unsigned>(e.first)); return std::abs(x - mx) > 14 || std::abs(z - mz) > 14; });
}
// Karte auf Höhe des Spielers. Beim Springen und auf Treppen wechselt die Höhe erst, wenn sie kurz gleich bleibt
void ebeneLesen(void* spieler, const spiel::Wege& w, ULONGLONG jetzt) {
    static std::unordered_map<long long, ULONGLONG> gefragt;
    static int zuletzt = 0;
    static ULONGLONG seit = 0, geprueft = 0, anders = 0;
    const int fuss = static_cast<int>(std::floor(g_blick.y - 1.61f));
    const bool fest = jetzt < g_festBis;
    if (!fest && jetzt - geprueft > 200) {  // wechselt erst, wenn es kurz so bleibt: in einer Tür soll die Karte nicht flackern
        geprueft = jetzt;
        bool frei = false;
        if (!g_decke && !gezaehlt(Karte, freiObenSicher(spieler, w, static_cast<int>(std::floor(g_blick.x)), fuss, static_cast<int>(std::floor(g_blick.z)), frei), jetzt)) return;
        if (frei == g_draussen) anders = jetzt;
        else if (jetzt - anders > 600) g_draussen = frei;
    }
    const int y = fest ? g_festY.load() : fuss + g_ebeneVersatz;
    if (y != zuletzt) { zuletzt = y; seit = jetzt; }
    if (y != g_ebeneY && (jetzt - seit > 300 || std::abs(y - g_ebeneY) > 2)) { g_ebeneY = y; gefragt.clear(); }
    if (g_ebenen.empty() || gefragt.size() > 4000) gefragt.clear();
    int bx = 0, bz = 0;
    if (!naechstes(g_ebenen, gefragt, fest ? 12 : 7, jetzt, bx, bz, [](const Ebene& e) { return e.y != g_ebeneY; })) return;
    static RohStueck r;
    r.da = false;
    gefragt[schluessel(bx, bz)] = jetzt;
    if (!gezaehlt(Karte, stueckSicher(spieler, w, bx, bz, g_ebeneY, r), jetzt) || !r.da) return;
    std::lock_guard s(g_sperre);
    aufraeumen(g_ebenen, 700);
    auto& z = g_ebenen[schluessel(bx, bz)];
    std::memcpy(z.farbe, r.farbe, sizeof z.farbe); std::memcpy(z.hoehe, r.hoehe, sizeof z.hoehe);
    z.zeit = jetzt; z.y = g_ebeneY;
}
// Höchstens ein Stück je Bild, damit das Spiel flüssig bleibt. Die Karten ändert nur dieser Faden, Lesen hier also ohne Sperre
void karteLesen(void* spieler, const spiel::Wege& w, ULONGLONG jetzt) {
    static std::unordered_map<long long, ULONGLONG> gefragt;
    static ULONGLONG zuletzt = 0;  // manche Bilder fragen die Kamera mehrmals
    if (g_blickZeit != jetzt || jetzt - zuletzt < 10) return;
    zuletzt = jetzt;
    if (weltkarte::ort(g_blick.welt, g_blick.dimension, g_blick.realm) || g_karteWelt != g_blick.welt || g_karteDimension != g_blick.dimension) {
        std::lock_guard s(g_sperre);
        g_karte.clear(); g_ebenen.clear(); gefragt.clear(); g_karteWelt = g_blick.welt; g_karteDimension = g_blick.dimension;
    }
    static int runde = 0;
    if ((jetzt < g_ebeneBis || jetzt < g_festBis) && (g_decke || ++runde % 4)) { ebeneLesen(spieler, w, jetzt); return; }  // die Weltkarte braucht weiter die Oberfläche
    if (g_decke) return;  // Nether: von oben sieht man nur die Decke
    if (gefragt.size() > 4000) gefragt.clear();
    int bx = 0, bz = 0;
    if (!naechstes(g_karte, gefragt, kRadius, jetzt, bx, bz, [](const Stueck&) { return false; })) return;
    static RohStueck r;
    r.da = false;
    gefragt[schluessel(bx, bz)] = jetzt;
    if (!gezaehlt(Karte, stueckSicher(spieler, w, bx, bz, kOberflaeche, r), jetzt) || !r.da) return;
    std::lock_guard s(g_sperre);
    aufraeumen(g_karte, 1500);
    auto& z = g_karte[schluessel(bx, bz)];
    std::memcpy(z.farbe, r.farbe, sizeof z.farbe); std::memcpy(z.hoehe, r.hoehe, sizeof z.hoehe);
    z.zeit = jetzt;
    std::uint32_t fertig[256];
    backen(z, stueckBei(bx, bz - 1), fertig);
    weltkarte::stueck(bx, bz, fertig);
    if (const Stueck* sued = stueckBei(bx, bz + 1)) { backen(*sued, &z, fertig); weltkarte::stueck(bx, bz + 1, fertig); }  // dessen Schatten hängt an diesem hier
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
        g.formArt = form[signaturen::kFormArt]; g.form = form[signaturen::kFormPlatz]; g.teile = 0;
        if (const Byte* te = eine(signaturen::kTeile); te && te[signaturen::kTeilePlatz] == g.form - 8) g.teile = te[signaturen::kTeilePlatz];  // liegt direkt davor. Sonst nur der Umriss
        g.beetAnzahl = nullptr;
        if (const Byte *ri = eine(signaturen::kBeetRichtung), *za = eine(signaturen::kBeetAnzahl); ri && za && za > ri && za - ri < 0x400 && ri[3] == g.formArt) {
            g.beetBits = zahl(ri + signaturen::kBeetBits); g.beetListe = zahl(ri + signaturen::kBeetListe);
            g.beetRichtung = ri + signaturen::kBeetRichtungNr + 4 + zahl(ri + signaturen::kBeetRichtungNr);
            if (feld(g.beetBits) && feld(g.beetListe)) g.beetAnzahl = za + signaturen::kBeetAnzahlNr + 4 + zahl(za + signaturen::kBeetAnzahlNr);
        }
        g.blockName = zahl(bn + signaturen::kBlockNameFeld) - 8;  // davor steht die Prüfzahl
        if (platz(g.zielLevel) && platz(g.ziel) && g.zielOrt >= 0x18 && platz(g.block) && platz(g.formArt) && platz(g.form) && feld(g.blockName)) g_fehler[Ziel].clear();
    }
    if (const auto li = imCode(basis, signaturen::kListe, 4); !li.empty() && g_fehler[Sicht].empty()) {
        g.liste = zahl(li[0] + signaturen::kListePlatz);
        bool gleich = platz(g.liste);
        for (auto* p : li) gleich = gleich && zahl(p + signaturen::kListePlatz) == g.liste && zahl(p + signaturen::kListeLevel) == g.level;
        if (gleich) g_fehler[Liste].clear();
    }
    if (g_fehler[Ziel].empty() && !imCode(basis, signaturen::kKasten, 1).empty() && !imCode(basis, signaturen::kMerkmale, 1).empty() && !imCode(basis, signaturen::kWesenArt, 1).empty()) g_fehler[Wesen].clear();
    if (const Byte* jetzt = eine(signaturen::kWertJetzt); jetzt && !imCode(basis, signaturen::kWerte, 1).empty()) {
        g.wertFeld = jetzt[signaturen::kWertFeld];
        if (g.wertFeld % 4 == 0 && g.wertFeld < 0x85) g_fehler[Werte].clear();
        if (const Byte* wa = eine(signaturen::kWeltArt)) { g.artLevel = zahl(wa + signaturen::kWeltArtLevel); g.artPlatz = zahl(wa + signaturen::kWeltArtPlatz); if (!feld(g.artLevel) || !platz(g.artPlatz)) g.artPlatz = 0; }  // fehlt es, zählt nur die eigene Spielart
    }
    if (g_fehler[Wesen].empty() && g_fehler[Werte].empty()) { g_fehler[Leben].clear(); g_fehler[Name].clear(); }
    if (const Byte* ro = eine(signaturen::kRolle); ro && g_fehler[Liste].empty()) {
        g.rechte = zahl(ro + signaturen::kRolleGroesse);
        bool passt = false;  // dieselbe Funktion sucht vorher nach der Kennzahl der Rechte
        for (int i = 0; i < 0x100; ++i) passt = passt || *reinterpret_cast<const unsigned*>(ro - i) == kRechteTeil;
        if (passt && feld(g.rechte)) g_fehler[Rolle].clear();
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
    if (!kamera || !w.fehler.empty() || !(sicht || ziel || liste || (items && (dran(Items, jetzt) || dran(Effekte, jetzt) || dran(Werte, jetzt))))) return;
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
            static Gleit selbst;
            gleiten(selbst, r.fuss);
            std::lock_guard s(g_sperre);
            g_blick = {r.fuss[0], r.fuss[1] + 1.62f, r.fuss[2], r.drehung, r.neigung, sichtfeld, dimension, name, {r.fuss[0], r.fuss[1] + 1.62f, r.fuss[2]}, oben, unten, realm};
            if (mitKamera) std::memcpy(g_blick.kamera, k, sizeof k);
            g_decke = dimension == 1;
            g_blickZeit = jetzt;
        }
        if (dran(Karte, jetzt)) karteLesen(spieler, w, jetzt);
        if (dran(Wesen, jetzt)) kaestenLesen(klient, spieler, w, jetzt);
    }
    if (ziel) {
        RohZiel r{};
        if (gezaehlt(Ziel, zielSicher(klient, spieler, w, r), jetzt)) {
            std::lock_guard s(g_sperre);
            g_zielDa = r.da; g_zielZeit = jetzt;
            if (r.da) { std::memcpy(g_ziel.ort, r.ort, sizeof r.ort); std::memcpy(g_ziel.umriss, r.umriss, sizeof r.umriss); g_ziel.teile.resize(r.teile); std::memcpy(g_ziel.teile.data(), r.teil, sizeof r.umriss * r.teile); g_ziel.seite = r.seite; g_ziel.name = r.name; }
        }
    }
    if (liste) {
        static RohListe r;
        r = {};
        listeZeit = jetzt;
        if (gezaehlt(Liste, listeSicher(spieler, r), jetzt)) {
            static std::unordered_map<long long, int> rollen;  // auch wer inzwischen weit weg ist, behält seine Rolle
            static std::string welt;
            static RohRollen o;
            o = {};
            const bool mit = dran(Rolle, jetzt) && gezaehlt(Rolle, rollenSicher(spieler, o), jetzt);
            std::lock_guard s(g_sperre);
            if (welt != g_blick.welt) { welt = g_blick.welt; rollen.clear(); }
            if (mit) for (int i = 0; i < o.zahl; ++i) rollen[o.nr[i]] = o.rolle[i];
            g_spieler.clear();
            for (int i = 0; i < r.zahl; ++i) if (r.name[i][0]) {
                const auto f = rollen.find(r.nr[i]);
                g_spieler.push_back({r.name[i], f == rollen.end() ? -1 : f->second, r.zahl == 1 || (mit && o.selbst && o.selbst == r.nr[i]), r.nr[i]});
            }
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
            for (int i = 0; auto& d : r.inventar) { if (d.anzahl) { h.inventar.push_back(ding(d)); h.belegt |= 1ull << i; } ++i; }
            std::lock_guard s(g_sperre);
            g_habe = std::move(h); g_habeZeit = jetzt;
        }
    }
    if (dran(Werte, jetzt)) {
        RohWerte r{};
        if (gezaehlt(Werte, werteSicher(spieler, r), jetzt) && r.hunger && r.wert[0] >= 0 && r.wert[0] < 1000) {
            std::lock_guard s(g_sperre);
            g_nahrung = {r.wert[0], r.saettigung && r.wert[1] >= 0 && r.wert[1] < 1000 ? r.wert[1] : 0, r.art};
            g_nahrungZeit = jetzt;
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
bool haltbarkeit(const void* stapel, int& schaden, int& hoechstens) { RohDing r{}; if (!dingSicher(stapel, r)) return false; schaden = r.schaden; hoechstens = r.hoechstens; return true; }
bool habe(Habe& aus) { wirf(Items); std::lock_guard s(g_sperre); if (!frisch(g_habeZeit)) return false; aus = g_habe; return true; }
void erwarte(Gruppe n) { wirf(n); }
bool effekte(std::vector<Effekt>& aus) { wirf(Effekte); std::lock_guard s(g_sperre); if (!frisch(g_effekteZeit)) return false; aus = g_effekte; return true; }
bool blick(Blick& aus) { wirf(Sicht); std::lock_guard s(g_sperre); if (!frisch(g_blickZeit)) return false; aus = g_blick; return true; }
bool ziel(Zielblock& aus) { wirf(Ziel); std::lock_guard s(g_sperre); if (!frisch(g_zielZeit) || !g_zielDa) return false; aus = g_ziel; return true; }
void kaestenWerte(int weite, bool alle, bool eigene) { g_kaestenWeite = weite; g_kaestenAlle = alle; g_kaestenEigen = eigene; }
bool kaesten(std::vector<Kasten>& aus, bool auchVerdeckte) {
    wirf(Wesen);
    std::lock_guard s(g_sperre);
    if (!frisch(g_kaestenZeit)) return false;
    aus = g_kaesten;
    if (!auchVerdeckte) std::erase_if(aus, [](const Kasten& k) { return k.verdeckt; });
    return true;
}
bool nahrung(Nahrung& aus) { wirf(Werte); std::lock_guard s(g_sperre); if (!frisch(g_nahrungZeit)) return false; aus = g_nahrung; return true; }
bool spieler(std::vector<Mitspieler>& aus) { wirf(Liste); std::lock_guard s(g_sperre); if (!frisch(g_spielerZeit)) return false; aus = g_spieler; return true; }
bool karte(int x, int z, std::uint32_t* aus) {
    wirf(Karte);
    std::lock_guard s(g_sperre);
    const bool ebene = GetTickCount64() < g_ebeneBis && (g_ebeneVersatz || !g_draussen);
    if (ebene ? g_ebenen.empty() : g_karte.empty() || g_decke) return false;
    auto bei = [&](int sx, int sz) -> const Stueck* { if (!ebene) return stueckBei(sx, sz); const auto f = g_ebenen.find(schluessel(sx, sz)); return f == g_ebenen.end() ? nullptr : &f->second; };
    constexpr int h = kKarte / 2;
    std::memset(aus, 0, sizeof *aus * kKarte * kKarte);
    for (int sz = (z - h) >> 4; sz <= (z + h - 1) >> 4; ++sz) for (int sx = (x - h) >> 4; sx <= (x + h - 1) >> 4; ++sx) {
        const Stueck* t = bei(sx, sz);
        if (!t) continue;
        std::uint32_t fertig[256];
        backen(*t, bei(sx, sz - 1), fertig);
        for (int i = 0; i < 256; ++i) {
            const int px = sx * 16 + (i & 15) - x + h, pz = sz * 16 + (i >> 4) - z + h;
            if (px >= 0 && pz >= 0 && px < kKarte && pz < kKarte && fertig[i]) aus[pz * kKarte + px] = fertig[i];
        }
    }
    return true;
}
bool ebene(int versatz) { g_ebeneVersatz = versatz; g_ebeneBis = GetTickCount64() + 500; return versatz || !g_draussen; }
void ebeneFest(int y) { g_festY = y; g_festBis = GetTickCount64() + 500; }
void ebeneBild(int x, int z, int n, int b, int h, std::uint32_t* aus) {
    wirf(Karte);
    std::lock_guard s(g_sperre);
    const int x0 = (static_cast<int>(std::floor(static_cast<double>(x) / n)) - b / 2) * n, z0 = (static_cast<int>(std::floor(static_cast<double>(z) / n)) - h / 2) * n;
    for (auto& [k, t] : g_ebenen) {
        if (t.y != g_festY) continue;
        const int sx = static_cast<int>(k >> 32) * 16, sz = static_cast<int>(static_cast<unsigned>(k)) * 16;
        if (sx + 16 <= x0 || sz + 16 <= z0 || sx >= x0 + b * n || sz >= z0 + h * n) continue;
        const auto nord = g_ebenen.find(schluessel(sx / 16, sz / 16 - 1));
        std::uint32_t fertig[256];
        backen(t, nord == g_ebenen.end() || nord->second.y != t.y ? nullptr : &nord->second, fertig);
        for (int i = 0; i < 256; ++i) {
            const int px = sx + (i & 15) - x0, pz = sz + (i >> 4) - z0;
            if (px >= 0 && pz >= 0 && px % n == 0 && pz % n == 0 && px / n < b && pz / n < h) aus[static_cast<size_t>(pz / n) * static_cast<size_t>(b) + static_cast<size_t>(px / n)] = fertig[i] ? fertig[i] : 0xFF1F1E1Eu;
        }
    }
}
bool hoeheEbene(int x, int z, int& y) {
    std::lock_guard s(g_sperre);
    const auto t = g_ebenen.find(schluessel(x >> 4, z >> 4));
    if (t == g_ebenen.end() || t->second.y != g_festY) return false;
    const int h = t->second.hoehe[(z & 15) * 16 + (x & 15)];
    y = h == kWand ? g_festY + 1 : h;
    return true;
}
int ebeneHoehe() { return g_ebeneY; }
bool hoehe(int x, int z, int& y) {
    std::lock_guard s(g_sperre);
    const Stueck* t = g_decke ? nullptr : stueckBei(x >> 4, z >> 4);
    if (t) y = t->hoehe[(z & 15) * 16 + (x & 15)];
    return t != nullptr;
}
std::string stellen(Gruppe n) {
    char b[300] = "gefunden";
    if (n == Items) std::snprintf(b, sizeof b, "Fach 0x%X, Haltbarkeit 0x%X, Name +0x%X, Hand 0x%X, Inventar +0x%X +0x%X", g.fach, g.haltbarkeit, g.itemName, g.hand, g.inventar, g.behaelter);
    if (n == Sicht) std::snprintf(b, sizeof b, "Level +0x%X, Daten 0x%X, Name +0x%X, Grenzen +0x%X +0x%X", g.level, g.weltDaten, g.weltName, g.oben, g.unten);
    if (n == Karte) std::snprintf(b, sizeof b, "Stueck 0x%X, Tiefe +0x%X +0x%X, Hoehen +0x%X, geladen +0x%X ab %d, Block 0x%X, Ton +0x%X 0x%X, Art +0x%X, Farbe 0x%X", g.stueck, g.stueckDimension, g.tief, g.hoehen, g.geladen, g.geladenAb, g.block, g.tonFeld, g.tonPlatz, g.art, g.farbePlatz);
    if (n == Ziel) std::snprintf(b, sizeof b, "Level 0x%X, Treffer 0x%X +0x%X, Form +0x%X 0x%X 0x%X, Name +0x%X, Kamera 0x%X +0x%X +0x%X, Blueten %s", g.zielLevel, g.ziel, g.zielOrt, g.formArt, g.form, g.teile, g.blockName, g.maler, g.malerSpieler, g.kamera, g.beetAnzahl ? "ja" : "nein");
    if (n == Liste) std::snprintf(b, sizeof b, "Spieler 0x%X", g.liste);
    if (n == Rolle) std::snprintf(b, sizeof b, "Rechte 0x%X Byte", g.rechte);
    if (n == Werte) std::snprintf(b, sizeof b, "Wert +0x%X", g.wertFeld);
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
    char b[520];
    const char* k[]{"", " (abgebrochen)"};
    std::snprintf(b, sizeof b, "Welt: Items %u-mal gelesen%s, Effekte %u-mal%s, Blick %u-mal%s, Karte %u-mal%s (%zu Stücke, Dimension %d), Ziel %u-mal%s, Spielerliste %u-mal%s, Wesen %u-mal%s, Hunger %u-mal%s, Leben %u-mal%s, Rollen %u-mal%s. Hitboxes aussortiert: %d entfernt, %d andere Dimension, %d unecht", g_gelesen[Items].load(), k[g_kaputt[Items]],
                  g_gelesen[Effekte].load(), k[g_kaputt[Effekte]], g_gelesen[Sicht].load(), k[g_kaputt[Sicht]], g_gelesen[Karte].load(), k[g_kaputt[Karte]], g_karte.size(), g_blick.dimension,
                  g_gelesen[Ziel].load(), k[g_kaputt[Ziel]], g_gelesen[Liste].load(), k[g_kaputt[Liste]], g_gelesen[Wesen].load(), k[g_kaputt[Wesen]], g_gelesen[Werte].load(), k[g_kaputt[Werte]], g_gelesen[Leben].load(), k[g_kaputt[Leben]], g_gelesen[Rolle].load(), k[g_kaputt[Rolle]], g_aussortiert[0].load(), g_aussortiert[1].load(), g_aussortiert[2].load());
    return b;
}

}  // namespace welt
