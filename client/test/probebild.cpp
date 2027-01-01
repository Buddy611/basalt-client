// Ersatz fürs Spiel mit echtem DirectX-12-Bild: lädt die Mod über wtsapi32.dll, spielt ein Skript mit
// Maus und Tastatur ab und speichert Bilder. Das Fenster liegt außerhalb des Bildschirms.
// Aufruf: probebild <hintergrund.rgba> <breite> <hoehe> <skript>
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <GameInput.h>
#include <wrl/client.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/gemeinsam/schnittstelle.h"
using Microsoft::WRL::ComPtr;
extern "C" __declspec(dllimport) BOOL WINAPI WTSRegisterSessionNotification(HWND, DWORD);
// Nachgebautes Spiel -> Spieler -> Dimension -> Biom, mit den Abständen aus 1.26.71.1
static float g_kaesten[128][8], (&g_koerper)[8] = g_kaesten[0], g_drehungen[128][4], (&g_drehung)[4] = g_drehungen[0], g_kopfDreh[128][2];
static unsigned char g_spieler[0x700], g_biom[0x200], g_weltDing[0x100];
static void* g_tabSpiel[0x200], *g_tabWelt[0x40], *g_spiel[0x90]{g_tabSpiel}, *g_kamera[2]{nullptr, g_spiel};
static bool g_inWelt = false; static int g_biomOrt[3];
static void* holeSpieler(void*) { return g_inWelt ? g_spieler : nullptr; }
static void* holeWelt(void* w) { return w; }
extern "C" void* attrappeBiom(void*, const int* ort) { std::memcpy(g_biomOrt, ort, sizeof g_biomOrt); return g_biom; }
extern "C" bool attrappeGueltig() { return true; }
template <class T> static void setzeFeld(void* p, int a, T w) { std::memcpy(static_cast<unsigned char*>(p) + a, &w, sizeof w); }
// Kamera für die Freecam: Wand bei x = g_wand, Boden bei y = Füße. Prüft, dass alle Angaben ankommen
extern "C" { extern void* volatile tabelleKamera[]; extern void* volatile tabelleRealm[]; }
static unsigned char g_hauptobjekt[0x1700], g_verwaltung[0x200], g_stand[0x80];
static float g_wand = 1e9f, g_boden = -1e9f; static bool g_strahlKaputt = false, g_kameraFalsch = false;
extern "C" float* kameraOrt(void*, float* aus, void* figur, float anteil) {
    g_kameraFalsch |= figur != reinterpret_cast<void*>(0x5678) || anteil != .25f;
    aus[0] = (g_koerper[0] + g_koerper[3]) / 2; aus[1] = g_koerper[1] + 1.62f; aus[2] = (g_koerper[2] + g_koerper[5]) / 2; reinterpret_cast<unsigned char*>(aus)[12] = 1; return aus; }
extern "C" float* kameraStrahl(void*, float* aus, const float* von, const float* bis) {
    if (g_strahlKaputt) *reinterpret_cast<volatile int*>(16) = 0;
    auto* da = reinterpret_cast<unsigned char*>(aus) + 12; std::memcpy(aus, bis, 12); *da = 0;
    if (von[0] < g_wand && bis[0] >= g_wand) { aus[0] = g_wand; *da = 1; } if (von[1] > g_boden && bis[1] <= g_boden) { aus[1] = g_boden; *da = 1; } return aus; }
static float g_kameraJetzt[4];
static void kameraFragen() { reinterpret_cast<float*(*)(void*, float*, void*, float)>(tabelleKamera[2])(g_kamera, g_kameraJetzt, reinterpret_cast<void*>(0x5678), .25f); }
// Klient mit den Maßen der Oberfläche, wie ihn das Fadenkreuz bekommt
float g_guiMass[2]{};
unsigned char g_guiAbfrage[]{0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xB9, 0x78, 6, 0, 0, 0x48, 0x85, 0xFF}, g_guiDaten[0x60]{};
void *g_guiTabelle[0x600 / 8]{}, *g_guiKlient[0x700 / 8]{};
extern "C" { extern void* volatile tabelleSicht; extern void* volatile tabelleHell; extern void* volatile tabelleKreuz; extern int volatile zaehlKreuz; }  // spielattrappe.asm

// Nachgebaute Items, Effekte und Landschaft, mit den Abständen aus 1.26.71.1
struct Sache { void* tab[1]; unsigned char rest[0x200]; void* zeiger; unsigned char stapel[0x40]; unsigned char zusatz[16]; unsigned char teil[0x20]; };
static Sache g_sachen[48]; static int g_sachenZahl = 0;
static void* g_tabSache[0x40]; static unsigned char g_leer[0x40];
static void* g_tabSpieler[0x80], *g_tabKiste[0x10], *g_tabLevel[0x150], *g_tabTon[4], *g_tabArt[0x90];
struct Kiste { void** tab = g_tabKiste; const void* fach[40]{}; } g_ruestungK, g_handK, g_inventarK;
static short holeHoechstens(void* s) { short m; std::memcpy(&m, static_cast<Sache*>(s)->teil + 0x10, 2); return m; }
static const void* holeFach(void* k, int nr) { auto* x = static_cast<Kiste*>(k); return x->fach[nr] ? x->fach[nr] : g_leer; }
static const void* holeHand(void*) { return g_inventarK.fach[0] ? g_inventarK.fach[0] : g_leer; }
extern "C" void* attrappeSchaden(void* zusatz, const void*) { return zusatz; }
static const void* sache(const char* name, int anzahl, int schaden = 0, int hoechstens = 0) {
    auto& s = g_sachen[g_sachenZahl++]; s = {}; s.tab[0] = nullptr; void** tab = g_tabSache; std::memcpy(&s, &tab, 8);
    auto* i = reinterpret_cast<unsigned char*>(&s); const std::string n = std::string("minecraft:") + name; static std::vector<std::string*> lang; lang.push_back(new std::string(n));
    setzeFeld<const char*>(i, 0xD8, lang.back()->c_str()); setzeFeld<size_t>(i, 0xE8, n.size()); setzeFeld<size_t>(i, 0xF0, 63);
    s.zeiger = &s; setzeFeld<void*>(s.stapel, 8, &s.zeiger); setzeFeld<void*>(s.stapel, 0x10, schaden ? s.zusatz : nullptr); setzeFeld<unsigned char>(s.stapel, 0x22, static_cast<unsigned char>(anzahl));
    setzeFeld<short>(s.zusatz, 8, static_cast<short>(schaden)); setzeFeld<int>(s.teil, 0x10, hoechstens); return s.stapel;
}
// Ablage der Bestandteile: ein Korb, zwei Einträge hintereinander
static unsigned char g_ablage[0x80], g_knoten[14][32], g_topf[14][0x60], g_effekt[8][0xA8], g_level[0x300], g_daten[0x400]; static size_t g_korb[1]{0}; static unsigned g_seite[2048];
static void *g_seiten[1]{g_seite}, *g_ruestungTeil[2]{&g_handK, &g_ruestungK}, *g_effektTeil[3], *g_inhalt[2][1]{{g_ruestungTeil}, {g_effektTeil}}, *g_inventarHalter[0x20];
static void effektListe(int zahl) { g_effektTeil[0] = g_effekt; g_effektTeil[1] = g_effekt + zahl; }
// Wesen: Kasten, Merkmale, Art. Platz 0 = Spieler selbst. Dazu die Werte des Spielers (Hunger, Sättigung)
static unsigned g_wesenNr[128], g_merkmale[128][6], g_arten[128], g_wesenSeite[2048]; static int g_wesenZahl = 1; static bool g_wesenKaputt = false;
static unsigned long long g_wertName[3][4]{{0, 77}, {0, 0x3C90C06ED4382C12u}, {0, 0x5185ACC9F6E9A50Bu}}; static unsigned char g_wertListe[3][0x88], g_wertTeil[128][80];
static unsigned long long g_lebenName[2]{0, 0xB1A77EE7B920668Eu}; static unsigned char g_lebenListe[128][0x88], g_rechte[128][0x5B8]; static long long g_einzig[128]; static void *g_einzigInhalt[1]{g_einzig}, *g_rechteInhalt[1]{g_rechte};
static void *g_wesenSeiten[1]{g_wesenSeite}, *g_wesenInhalt[3][1]{{g_kaesten}, {g_merkmale}, {g_arten}}, *g_wertInhalt[1]{g_wertTeil}, *g_modusInhalt[1]; static int g_modus[2]{0, 0}, g_wesenOrt[128]; static unsigned g_wegSeite[2048]; static void *g_wegSeiten[1]{g_wegSeite}, *g_ortInhalt[1]{g_wesenOrt};
static unsigned char g_kennung[128][0xB8]; static void* g_kennungInhalt[1]{g_kennung};  // Art der Wesen als Text, ab 0x10 wie im Spiel nicht vorausgesetzt
static void kennungSetzen(int nr, const std::string& n) { const std::string teil[2]{"minecraft", n.substr(0, 15)}; for (int j = 0; j < 2; ++j) { std::memset(g_kennung[nr] + 8 + 32 * j, 0, 32); std::memcpy(g_kennung[nr] + 8 + 32 * j, teil[j].data(), teil[j].size()); const size_t z[2]{teil[j].size(), 15}; std::memcpy(g_kennung[nr] + 24 + 32 * j, z, 16); } }
static int g_wellen = 0;
static int hoehe(int x, int z) { return 64 + static_cast<int>(std::lround(7 * std::sin((x + g_wellen) / 13.) * std::cos(z / 17.) + 3 * std::sin(z / 5.))); }
struct Block { void* leer[13]; void* art; unsigned char mehr[0xB8]; unsigned short bits; } g_block[5]; static_assert(offsetof(Block, art) == 0x68 && offsetof(Block, bits) == 0x128); static void *g_art[0x40]{g_tabArt}, *g_luft[0x40];  // g_luft erst, wenn es Wesen gibt
struct Fest { float f[4]; unsigned char ton; } g_fest[5]{{}, {{.45f, .7f, .25f, 1}, 1}, {{.25f, .35f, 1, .9f}, 0}, {}, {{0, 0, 0, 0}, 0}};
// Blütenbeet: zwei Zustände im Baum der Blockart wie im Spiel, die Nummern stehen an fester Stelle
extern "C" { unsigned long long attrappeRichtung = 0x96, attrappeAnzahl = 0x14; }
struct Zustand { Zustand* kind[3]; unsigned char leer, ende; unsigned long long nr; int werte, bits, bis, maske; }; static_assert(offsetof(Zustand, ende) == 0x19 && offsetof(Zustand, nr) == 0x20 && offsetof(Zustand, bis) == 0x30);
static Zustand g_zustandKopf{{&g_zustandKopf, &g_zustandKopf, &g_zustandKopf}, 0, 1, 0, 0, 0, 0, 0}, g_zustandAnzahl{{&g_zustandKopf, &g_zustandKopf, &g_zustandKopf}, 0, 0, 0x14, 8, 3, 2, 7}, g_zustandRichtung{{&g_zustandAnzahl, &g_zustandKopf, &g_zustandKopf}, 0, 0, 0x96, 4, 2, 4, 24};
static bool g_haus = false;  // Haus um (0, 0): Dach auf 80, Wände, eine Innenwand mit Tür, Boden auf 66
static bool imHaus(int x, int z) { return g_haus && std::abs(x) <= 14 && std::abs(z) <= 14; }
static unsigned char g_treffer[0x88];
static void luftAn();
static bool istPlatte(const int* o);
static bool istZiel(const int* o) { return !std::memcmp(o, g_treffer + 0x20, 12) && !*reinterpret_cast<const int*>(g_treffer + 0x18); }
static const void* holeBlock(void*, const int* o) {
    if (g_block[0].art == g_luft && (istZiel(o) || istPlatte(o))) return &g_block[1];
    if (imHaus(o[0], o[2])) { const bool wand = std::abs(o[0]) == 14 || std::abs(o[2]) == 14 || (o[2] == 0 && std::abs(o[0]) > 2); return &g_block[o[1] > 80 ? 0 : o[1] == 80 || o[1] <= 66 ? 3 : wand ? 1 : 0]; }
    const int h = hoehe(o[0], o[2]); return &g_block[o[1] >= h && o[1] > 61 ? 0 : h <= 61 ? 2 : h <= 63 ? 3 : 1]; }
extern "C" const void* attrappeFest(const void* b) { const auto i = static_cast<const Block*>(b) - g_block; return i == 1 || i == 2 ? &g_fest[i] : nullptr; }
static void* g_ton[1]{g_tabTon};
extern "C" void* attrappeTon(unsigned char) { return g_ton; }
static float* holeTon(void*, float* aus, void*, const int*) { for (int i = 0; i < 4; ++i) aus[i] = i < 3 ? 1.f : 0.f; return aus; }
static float* holeFarbe(void*, float* aus, void*, const int*, const void* b) { const bool sand = static_cast<const Block*>(b) - g_block == 3; aus[0] = sand ? .95f : 0; aus[1] = sand ? .9f : 0; aus[2] = sand ? .64f : 0; aus[3] = sand ? 1.f : 0; return aus; }
static unsigned char g_chunk[0x1000], g_dimension[0x100]; static bool g_karteKaputt = false;
static void* holeStueck(void*, const int* o) {
    if (g_karteKaputt) return reinterpret_cast<void*>(0x10);
    const int x0 = o[0] & ~15, z0 = o[2] & ~15; g_chunk[0xF0] = 0x0B; setzeFeld<void*>(g_chunk, 0x58, g_dimension); setzeFeld<short>(g_dimension, 0xC8, -64);
    for (int i = 0; i < 256; ++i) setzeFeld<short>(g_chunk, 0xC68 + i * 2, static_cast<short>((imHaus(x0 + (i & 15), z0 + (i >> 4)) ? 81 : std::max(hoehe(x0 + (i & 15), z0 + (i >> 4)), 62)) + 64)); return g_chunk;
}
static void* holeDaten(void*) { return g_daten; }
static void weltName(const std::string& n, int oben, int unten) {
    static std::string lang; lang = n + std::string(20, 0); setzeFeld<const char*>(g_daten, 0x2B0, lang.c_str()); setzeFeld<size_t>(g_daten, 0x2C0, n.size()); setzeFeld<size_t>(g_daten, 0x2C8, 40);
    setzeFeld<short>(g_weltDing, 0x38, static_cast<short>(oben)); setzeFeld<short>(g_weltDing, 0x3A, static_cast<short>(unten));
}
// Kamera, angesehener Block, Spielerliste
static unsigned char g_maler[0x500], g_malerSpieler[0x1200]; static float g_dahinter = 0, g_formHoch = 1;
static void* holeMaler(void*) {
    const float t = g_drehung[1] * .0174533f; const float k[]{(g_koerper[0] + g_koerper[3]) / 2 + std::sin(t) * g_dahinter, g_koerper[1] + 1.62f, (g_koerper[2] + g_koerper[5]) / 2 - std::cos(t) * g_dahinter};
    std::memcpy(g_malerSpieler + 0x660, k, sizeof k); setzeFeld<void*>(g_maler, 0x488, g_malerSpieler); return g_maler;
}
static void* holeLevel(void*) { return g_level; }
static bool g_zielKaputt = false, g_listeKaputt = false;
static void* holeTreffer(void*) { return g_zielKaputt ? reinterpret_cast<void*>(16) : g_treffer; }
static const float* holeForm(void*, const void*, void*, const int* o, float* p) { for (int i = 0; i < 6; ++i) p[i] = static_cast<float>(o[i % 3]) + (i == 4 ? istPlatte(o) ? .5f : g_formHoch : i / 3); return p; }
static void luftAn() { std::memcpy(g_luft, g_art, sizeof g_art); std::memcpy(reinterpret_cast<char*>(g_luft) + 0xF0, "minecraft:air", 14); setzeFeld<size_t>(g_luft, 0x100, 13); setzeFeld<size_t>(g_luft, 0x108, 15); g_block[0].art = g_luft; }
static bool g_treppe = false;  // der angesehene Block ist eine Treppe, Stufe nach Norden (-z)
static bool g_platte = false;  // auf dem angesehenen Block liegt eine halbe Stufe
static bool istPlatte(const int* o) { const int u[]{o[0], o[1] - 1, o[2]}; return g_platte && istZiel(u); }
static void holeTeile(void*, const void*, void*, const int* o, const float*, void* liste) {
    auto*& bis = static_cast<float**>(liste)[1];
    auto dazu = [&](float y0, float y1, float z0) { const float k[]{0, y0, z0, 1, y1, 1}; for (int i = 0; i < 6; ++i) *bis++ = static_cast<float>(o[i % 3]) + k[i]; };
    if (g_treppe && istZiel(o)) { dazu(0, .5f, 0); dazu(.5f, 1, .5f); } else dazu(0, 1.5f, 0);  // höher als der Umriss, wie bei Zäunen
}
struct Knoten { Knoten* naechster; void* vorher; unsigned char uuid[16]; long long nr; unsigned char davor[0x10]; std::string name; }; static_assert(offsetof(Knoten, name) == 0x38);
static Knoten g_kopf{&g_kopf}, g_leute[200]; static struct { void* leer; Knoten* kopf; size_t zahl; } g_liste{nullptr, &g_kopf, 0};
static void* holeListe(void*) { return g_listeKaputt ? reinterpret_cast<void*>(16) : &g_liste; }
// Shulkerkiste mit Zusatzdaten wie im Spiel
struct KisteFach { void** tab; unsigned char slot[16], zahl[16]; struct { void* leer; std::string t; } name; }; static KisteFach g_kisteFach[27]; static void* g_kisteZeiger[27];
static struct { void* leer; void **von, **bis; } g_kisteListe; static unsigned char g_kisteStapel[0x40], g_hinweisDing[0x80]; static std::string g_kisteText; static bool g_kisteKaputt = false;
struct Wort { const char* t; size_t n; }; static void* g_tabFach[8]; static int fachArt(void*) { return 10; }
extern "C" const void* kisteByte(const void* t, const Wort* n) { auto* f = static_cast<const KisteFach*>(t); return n->t[0] == 'S' ? f->slot : f->zahl; }
extern "C" const void* kisteName(const void* t, const Wort*) { return &static_cast<const KisteFach*>(t)->name; }
extern "C" const void* kisteListe(const void*, const Wort*) { return g_kisteKaputt ? reinterpret_cast<void*>(16) : &g_kisteListe; }
extern "C" void* tabelleItem[];
extern "C" void itemText(void*, const void*, void*, std::string* aus, bool) { *aus = "Diamond Pickaxe"; }
extern "C" void itemAnhang(std::string* aus, const std::string* dazu) { *aus += *dazu; }
extern "C" short itemHoechstens(void* s) { return holeHoechstens(s); }
// „Trash Slot“: linker Klick nimmt einen Stapel auf oder wirft ihn in das Löschfeld. Felder wie im Kreativ-Inventar, Oberfläche 4-fach, um g_felderLinks verschoben
static int g_felderLinks = 0; static bool g_haelt = false, g_kreativ = false;  // g_kreativ = großes Kreativ-Inventar: nur die Schnellleiste, 22 tiefer
static int g_weltArt = 0; static void* holeWeltArt(void*) { return reinterpret_cast<void*>(static_cast<intptr_t>(g_weltArt)); }
static void feldKlick(int x, int y) {
    const double gx = (x - 960) / 4., gy = (y - 540) / 4.;
    if (std::abs(gx - 180) < 10 && std::abs(gy - 68) < 10) { g_haelt = false; return; }
    if (std::abs(gy + 93) < 9 && std::abs(gx - 110) < 12 && g_kreativ) { g_kreativ = false; g_felderLinks = -75; return; }
    if (std::abs(gy + 93) < 9 && std::abs(gx + 17.5) < 12 && !g_kreativ && g_felderLinks == -75) { g_kreativ = true; return; }
    for (int i = 0; i < (g_kreativ ? 9 : 36); ++i) { const double fx = 3 + 18 * (i % 9) + (g_kreativ ? -75 : g_felderLinks), fy = g_kreativ ? 91 : i < 9 ? 69 : 12 + 18 * (i / 9 - 1);
        if (std::abs(gx - fx) < 9 && std::abs(gy - fy) < 9 && !g_haelt && g_inventarK.fach[i]) { g_inventarK.fach[i] = nullptr; g_haelt = true; } }
}
static void inventarSoll(int soll) { int da = 0; for (int nr = 0; nr < 36; ++nr) da += g_inventarK.fach[nr] != nullptr; std::printf("%s: Inventar %d (soll %d)\n", da == soll ? "ok" : "FEHLER", da, soll); }
static void textSoll(int schaden, int hoechstens, const std::string& soll) {  // ~ = Leerzeichen, | = neue Zeile
    const void* s = sache("diamond_pickaxe", 1, schaden, hoechstens); void* ding = *static_cast<void**>(*reinterpret_cast<void* const*>(static_cast<const unsigned char*>(s) + 8));
    const void* tab = tabelleItem; std::memcpy(ding, &tab, 8); std::string aus, z;
    reinterpret_cast<void (*)(void*, const void*, void*, std::string*, bool)>(tabelleItem[53])(ding, s, nullptr, &aus, false);
    for (char c : aus) z += c == ' ' ? '~' : c == '\n' ? '|' : c;
    std::printf("%s: Text %s\n", z == soll ? "ok" : "FEHLER", z.c_str());
}
extern "C" void kisteText(void*, const void*, void*, std::string* aus, bool) { *aus = g_kisteText; }
extern "C" int kisteHinweis(void*, void*, void*, void*) { return 1; }
struct HandelName { const char* t; size_t n; };
extern "C" void handelEintrag(int* ablage, const HandelName* n, const bool* ja) { *ablage = std::string_view(n->t, n->n) == "#trade_toggle_enabled" && *ja ? 1 : -1; }
extern "C" void chatEintrag(int* ablage, const HandelName* n, const bool* ja) { *ablage = std::string_view(n->t, n->n) == "#editor_chat_visible" && !*ja ? 1 : -1; }
extern "C" void chatOrtEintrag(float* ablage, const HandelName* n, const float* v) { if (std::string_view(n->t, n->n) == "#editor_chat_offset") { ablage[1] = v[0]; ablage[2] = v[1]; } }
extern "C" { extern void* volatile tabelleHandel; extern void* volatile tabelleHud; }
extern "C" { extern void* volatile tabelleAnsicht; extern void* volatile tabelleFigur; extern void* volatile tabelleKiste; extern void* volatile tabelleHinweis; extern int volatile wertAnsicht; extern int volatile zaehlFigur; int frageRahmen(); int rufeRahmen(void*, void*); extern void* dingRahmen; }
// Minecrafts Zeichenstift für den Rahmen: merkt sich nur, was ankommt
static unsigned char g_stift[0x300], g_stiftKontext[0x40], g_stiftBild[0xC0]; static float g_stiftFarbe[5]; static std::vector<std::array<float, 3>> g_punkte; static int g_stiftSoll = -1; static bool g_stiftFalsch = false; static std::vector<std::array<float, 16>> g_vierecke;
extern "C" void stiftBeginn(void* s, int art, int zahl) { g_stiftFalsch = g_stiftFalsch || s != g_stift || art != 1 || g_stiftSoll >= 0; g_stiftSoll = zahl; g_punkte.clear(); }
extern "C" void stiftPunkt(void* s, float x, float y, float z) { g_stiftFalsch = g_stiftFalsch || s != g_stift || g_stiftSoll < 0; g_punkte.push_back({x, y, z}); }
extern "C" void stiftAus(void* bild, void* s, void* material, void* ohne) {
    g_stiftFalsch = g_stiftFalsch || bild != g_stiftBild || s != g_stift || material != g_malerSpieler + 0x10F0 || static_cast<unsigned char*>(ohne)[0x18] || reinterpret_cast<unsigned char*>(g_stiftFarbe)[16] != 1 || static_cast<int>(g_punkte.size()) != g_stiftSoll;
    for (size_t i = 0; i + 8 <= g_punkte.size(); i += 8) { std::array<float, 16> v; for (int k = 0; k < 12; ++k) v[k] = g_punkte[i + k / 3][k % 3]; std::memcpy(&v[12], g_stiftFarbe, 16); g_vierecke.push_back(v); }
    g_stiftSoll = -1;
}
static void* g_drehInhalt[1]; static void* g_kopfInhalt[1];
static void* gibOptionen(void*) { return &dingRahmen; }
static int malRahmen() {  // wie Minecraft je Bild einmal. 1 = sein eigener Rahmen
    static void* tabelle[0x4B0 / 8]; static void* klient = tabelle; tabelle[0x4A8 / 8] = reinterpret_cast<void*>(gibOptionen);
    setzeFeld<void*>(g_malerSpieler, 0x1168, &klient); setzeFeld<void*>(g_stiftKontext, 0x28, g_stiftBild); setzeFeld<void*>(g_stiftBild, 0xB0, g_stift); setzeFeld<void*>(g_stiftBild, 0x30, g_stiftFarbe);
    g_vierecke.clear(); return frageRahmen() ? rufeRahmen(g_malerSpieler, g_stiftKontext) : 0;
}
static void aufbauen() {
    g_tabSpiel[0x508 / 8] = reinterpret_cast<void*>(holeMaler); g_tabSpiel[0x478 / 8] = reinterpret_cast<void*>(holeLevel); g_tabLevel[0xA78 / 8] = reinterpret_cast<void*>(holeTreffer); g_tabLevel[0x9F8 / 8] = reinterpret_cast<void*>(holeListe);
    g_tabArt[0x38 / 8] = reinterpret_cast<void*>(holeTeile); g_tabArt[0x40 / 8] = reinterpret_cast<void*>(holeForm); std::memcpy(reinterpret_cast<char*>(g_art) + 0xF0, "minecraft:stone", 15); setzeFeld<size_t>(g_art, 0x100, 15); setzeFeld<size_t>(g_art, 0x108, 15); setzeFeld<int>(g_treffer, 0x18, 3); g_tabFach[0x28 / 8] = reinterpret_cast<void*>(fachArt);
    g_tabSpieler[0x268 / 8] = reinterpret_cast<void*>(holeHand); setzeFeld<void*>(g_spieler, 0, g_tabSpieler); g_tabKiste[7] = reinterpret_cast<void*>(holeFach); g_tabSache[0x118 / 8] = reinterpret_cast<void*>(holeHoechstens);
    g_tabLevel[0x468 / 8] = reinterpret_cast<void*>(holeWeltArt); g_tabLevel[0x570 / 8] = reinterpret_cast<void*>(holeDaten); setzeFeld<void*>(g_level, 0, g_tabLevel); setzeFeld<void*>(g_spieler, 0x200, g_level); g_tabTon[1] = reinterpret_cast<void*>(holeTon); g_tabArt[0x408 / 8] = reinterpret_cast<void*>(holeFarbe);
    setzeFeld<void*>(g_weltDing, 0, g_tabWelt); g_tabWelt[0x148 / 8] = reinterpret_cast<void*>(holeStueck); g_tabWelt[0x10 / 8] = reinterpret_cast<void*>(holeBlock); for (auto& b : g_block) b.art = g_art;
    setzeFeld<void*>(g_spieler, 0x10, g_ablage); setzeFeld<unsigned>(g_spieler, 0x18, 0x40005); g_seite[5] = 0x40000;
    setzeFeld<void*>(g_ablage, 0x48, g_korb); setzeFeld<void*>(g_ablage, 0x50, g_korb + 1); setzeFeld<void*>(g_ablage, 0x68, g_knoten);
    static const unsigned teilNr[14]{0xB06141A9, 0xE6A1B550, 0xBAC1B3CF, 0xC67426F3, 0x4F6BA419, 0xFD3B0613, 0x88D3EDDF, 0xAF993816, 0x4434E84F, 0x18F957AF, 0x68B75D48, 0xDEB6534F, 0x75DF36B7, 0xBABE7211}; g_drehInhalt[0] = g_drehungen; g_kopfInhalt[0] = g_kopfDreh; for (auto& q : g_wegSeite) q = 0xFFFFFFFF; g_modusInhalt[0] = g_modus;
    for (int i = 0; i < 14; ++i) { setzeFeld<size_t>(g_knoten[i], 0, i == 13 ? ~size_t{0} : static_cast<size_t>(i + 1)); setzeFeld<unsigned>(g_knoten[i], 8, teilNr[i]); setzeFeld<void*>(g_knoten[i], 0x10, g_topf[i]);
        setzeFeld<void*>(g_topf[i], 8, g_seiten); setzeFeld<void*>(g_topf[i], 0x10, g_seiten + 1); setzeFeld<void*>(g_topf[i], 0x50, i < 2 ? static_cast<void*>(g_inhalt[i]) : i < 5 ? g_wesenInhalt[i - 2] : i == 5 ? g_wertInhalt : i == 6 ? g_modusInhalt : i == 7 ? g_ortInhalt : i == 9 ? g_einzigInhalt : i == 10 ? g_rechteInhalt : i == 11 ? g_kennungInhalt : i == 12 ? g_drehInhalt : i == 13 ? g_kopfInhalt : nullptr);
        if (i == 7 || i == 5 || i > 8) { setzeFeld<void*>(g_topf[i], 8, g_wesenSeiten); setzeFeld<void*>(g_topf[i], 0x10, g_wesenSeiten + 1); } if (i == 8) { setzeFeld<void*>(g_topf[i], 8, g_wegSeiten); setzeFeld<void*>(g_topf[i], 0x10, g_wegSeiten + 1); }
        if ((i > 1 && i < 5) || i == 10) { setzeFeld<void*>(g_topf[i], 8, g_wesenSeiten); setzeFeld<void*>(g_topf[i], 0x10, g_wesenSeiten + 1); setzeFeld<void*>(g_topf[i], 0x20, g_wesenNr); setzeFeld<void*>(g_topf[i], 0x28, g_wesenNr + 1); } }
    g_wesenNr[0] = 0x40005; g_wesenSeite[5] = 0x40000; g_arten[0] = 0x13F; kennungSetzen(0, "player");
    for (int i = 0; i < 3; ++i) { setzeFeld<void*>(g_wertListe[i], 8, g_wertName[i]); setzeFeld<float>(g_wertListe[i], 0x7C, i == 1 ? 13.f : i == 2 ? 5.f : 99.f); }
    setzeFeld<void*>(g_wertTeil[0], 0x18, g_wertListe); setzeFeld<void*>(g_wertTeil[0], 0x20, g_wertListe + 3); g_wertName[0][1] = 0xB1A77EE7B920668Eu; setzeFeld<float>(g_wertListe[0], 0x7C, 18.f); setzeFeld<float>(g_wertListe[0], 0x78, 20.f);
    for (int i = 1; i < 128; ++i) { setzeFeld<void*>(g_wertTeil[i], 0x18, g_lebenListe[i]); setzeFeld<void*>(g_wertTeil[i], 0x20, g_lebenListe[i]); setzeFeld<void*>(g_lebenListe[i], 8, g_lebenName); }
    g_inventarHalter[0xB8 / 8] = &g_inventarK; setzeFeld<void*>(g_spieler, 0x5F8, g_inventarHalter); effektListe(0); weltName("Meine Welt", 320, -64);
}

static void muss(HRESULT h, const char* was) { if (FAILED(h)) { std::printf("FEHLER %s 0x%08lX\n", was, static_cast<unsigned long>(h)); std::exit(20); } }

static int g_spielEreignisse = 0;  // Maus- und Tastendrücke, die beim "Spiel" ankommen
static bool g_unten[256];           // Tasten, die das "Spiel" für gedrückt hält
static int g_schliessen = 0;       // wie oft das Spiel schließen sollte
static LRESULT CALLBACK spielProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_CLOSE) { ++g_schliessen; return 0; }
    if (m == WM_LBUTTONDOWN || m == WM_RBUTTONDOWN || m == WM_KEYDOWN || m == WM_MOUSEWHEEL) ++g_spielEreignisse;
    if (m == WM_LBUTTONDOWN) feldKlick(static_cast<short>(LOWORD(b)), static_cast<short>(HIWORD(b)));
    if ((m == WM_KEYDOWN || m == WM_KEYUP) && a < 256) g_unten[a] = m == WM_KEYDOWN;
    if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP) g_unten[VK_LBUTTON] = m == WM_LBUTTONDOWN;
    if (m == WM_RBUTTONDOWN || m == WM_RBUTTONUP) g_unten[VK_RBUTTON] = m == WM_RBUTTONDOWN;
    return DefWindowProcW(w, m, a, b);
}

static UINT g_vsync = 0;
struct Spiel {
    HWND w{}; UINT b, h;
    ComPtr<ID3D12Device> g; ComPtr<ID3D12CommandQueue> q; ComPtr<IDXGISwapChain3> k; ComPtr<ID3D12CommandAllocator> a; ComPtr<ID3D12GraphicsCommandList> l;
    ComPtr<ID3D12Fence> f; ComPtr<ID3D12Resource> hinten, lesen; ComPtr<ID3D12InfoQueue> meldungen; UINT64 n = 0; HANDLE e = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    UINT zeile() const { return (b * 4 + 255) & ~255u; }
    void warten() { muss(q->Signal(f.Get(), ++n), "Signal"); if (f->GetCompletedValue() < n) { f->SetEventOnCompletion(n, e); WaitForSingleObject(e, 5000); } }
    void puffer(D3D12_HEAP_TYPE t, D3D12_RESOURCE_STATES z, ComPtr<ID3D12Resource>& r) {
        D3D12_HEAP_PROPERTIES hp{t}; D3D12_RESOURCE_DESC d{D3D12_RESOURCE_DIMENSION_BUFFER, 0, UINT64(zeile()) * h, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0}, D3D12_TEXTURE_LAYOUT_ROW_MAJOR};
        muss(g->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, z, nullptr, IID_PPV_ARGS(&r)), "Puffer");
    }
    void hintergrund(const std::string& datei, UINT qb, UINT qh) {
        puffer(D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_GENERIC_READ, hinten); puffer(D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST, lesen);
        std::ifstream i(datei, std::ios::binary); std::vector<unsigned char> p(size_t(qb) * qh * 4); i.read(reinterpret_cast<char*>(p.data()), p.size());
        unsigned char* z; hinten->Map(0, nullptr, reinterpret_cast<void**>(&z));
        for (UINT y = 0; y < h; ++y) for (UINT x = 0; x < b; ++x) std::memcpy(z + size_t(y) * zeile() + x * 4, &p[(size_t(y) * qh / h * qb + size_t(x) * qb / b) * 4], 4);
        hinten->Unmap(0, nullptr);
    }
    void ausfuehren(auto&& was) {
        a->Reset(); l->Reset(a.Get(), nullptr); was(); muss(l->Close(), "Close"); ID3D12CommandList* x[]{l.Get()}; q->ExecuteCommandLists(1, x); warten();
    }
    void barriere(ID3D12Resource* r, D3D12_RESOURCE_STATES v, D3D12_RESOURCE_STATES n2) {
        D3D12_RESOURCE_BARRIER x{}; x.Transition = {r, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, v, n2}; l->ResourceBarrier(1, &x);
    }
    UINT bild() {
        MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }
        const UINT i = k->GetCurrentBackBufferIndex(); ComPtr<ID3D12Resource> r; k->GetBuffer(i, IID_PPV_ARGS(&r));
        ausfuehren([&] {
            barriere(r.Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_DEST);
            D3D12_TEXTURE_COPY_LOCATION nach{r.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, von{hinten.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
            von.PlacedFootprint = {0, {DXGI_FORMAT_R8G8B8A8_UNORM, b, h, 1, zeile()}};
            l->CopyTextureRegion(&nach, 0, 0, 0, &von, nullptr);
            barriere(r.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PRESENT);
        });
        const HRESULT p = k->Present(g_vsync, 0); if (FAILED(p)) { std::printf("Geraet: 0x%08lX\n", static_cast<unsigned long>(g->GetDeviceRemovedReason())); muss(p, "Present"); }
        Sleep(8); return i;
    }
    void speichern(UINT i, const std::string& datei) {
        ComPtr<ID3D12Resource> r; k->GetBuffer(i, IID_PPV_ARGS(&r));
        ausfuehren([&] {
            barriere(r.Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE);
            D3D12_TEXTURE_COPY_LOCATION von{r.Get(), D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX, {}}, nach{lesen.Get(), D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT, {}};
            nach.PlacedFootprint = {0, {DXGI_FORMAT_R8G8B8A8_UNORM, b, h, 1, zeile()}};
            l->CopyTextureRegion(&nach, 0, 0, 0, &von, nullptr);
            barriere(r.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PRESENT);
        });
        unsigned char* z; lesen->Map(0, nullptr, reinterpret_cast<void**>(&z));
        std::ofstream o(datei, std::ios::binary); o << "P6\n" << b << " " << h << "\n255\n";
        std::string s; s.reserve(size_t(b) * h * 3);
        for (UINT y = 0; y < h; ++y) for (UINT x = 0; x < b; ++x) s.append(reinterpret_cast<char*>(z + size_t(y) * zeile() + x * 4), 3);
        o << s; lesen->Unmap(0, nullptr);
    }
};

// PROBE_DIREKT: Mod ohne den Lader (wtsapi32.dll) starten, für Bilder vom Menü
static DWORD WINAPI direkt(void*) {
    static wchar_t o[1024]; GetEnvironmentVariableW(L"JAVACLIENT_TESTORDNER", o, 1024);
    HMODULE m = LoadLibraryW(L"javaclient\\client.dll"); auto f = m ? reinterpret_cast<ClientStartFn>(GetProcAddress(m, "ClientStart")) : nullptr;
    const StartInfo i{sizeof(StartInfo), o, 0}; if (!f || !o[0]) { std::puts("FEHLER: client.dll nicht geladen"); return 1; } return f(&i);
}

// Im Spiel stehen diese Funktionen nicht in der Sprungliste von Windows (CFG). Wer sie ohne guard(nocf) ruft, stürzt ab: hier genauso
#pragma comment(lib, "mincore.lib")  // SetProcessValidCallTargets, über GetProcAddress sperrt Windows sie selbst
extern "C" { void beginnRahmen(); }
static void wieImSpielGesperrt() {
    void* alle[]{reinterpret_cast<void*>(stiftPunkt), reinterpret_cast<void*>(stiftAus), reinterpret_cast<void*>(beginnRahmen), reinterpret_cast<void*>(handelEintrag), reinterpret_cast<void*>(chatEintrag), reinterpret_cast<void*>(chatOrtEintrag), reinterpret_cast<void*>(itemAnhang), reinterpret_cast<void*>(attrappeSchaden), reinterpret_cast<void*>(attrappeFest), reinterpret_cast<void*>(attrappeTon)};
    int nr = 0, gut = 0;
    for (void* f : alle) {
        MEMORY_BASIC_INFORMATION m{}; VirtualQuery(f, &m, sizeof m);
        CFG_CALL_TARGET_INFO z{static_cast<ULONG_PTR>(static_cast<char*>(f) - static_cast<char*>(m.BaseAddress)), 0};
        if (SetProcessValidCallTargets(GetCurrentProcess(), m.BaseAddress, m.RegionSize, 1, &z)) ++gut; else std::printf("CFG: %d nicht gesperrt (%lu, Rest %d)\n", nr, GetLastError(), static_cast<int>(z.Offset & 15));
        ++nr;
    }
    std::printf("CFG: %d von %d gesperrt\n", gut, nr);
}
int main(int n, char** arg) {
    if (n < 5) return 2;
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // auch nach einem Absturz lesbar
    wieImSpielGesperrt();
    if (GetEnvironmentVariableW(L"PROBE_DIREKT", nullptr, 0)) CloseHandle(CreateThread(nullptr, 0, direkt, nullptr, 0, nullptr));
    const std::string grund = arg[1]; const UINT qb = std::atoi(arg[2]), qh = std::atoi(arg[3]);
    SetErrorMode(SEM_NOGPFAULTERRORBOX);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Spiel s; s.b = qb; s.h = qh;
    WNDCLASSEXW c{sizeof c}; c.lpfnWndProc = spielProc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"Probebild"; RegisterClassExW(&c);
    s.w = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"Probebild", L"Probebild", WS_POPUP, -20000, -20000, s.b, s.h, nullptr, nullptr, c.hInstance, nullptr);
    ShowWindow(s.w, SW_SHOWNOACTIVATE);
    ComPtr<ID3D12Debug> debug; if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) { debug->EnableDebugLayer(); std::puts("DirectX-Pruefung an"); } else std::puts("DirectX-Pruefung nicht installiert");
    muss(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&s.g)), "Geraet"); s.g.As(&s.meldungen);
    D3D12_COMMAND_QUEUE_DESC qd{D3D12_COMMAND_LIST_TYPE_DIRECT}; muss(s.g->CreateCommandQueue(&qd, IID_PPV_ARGS(&s.q)), "Schlange");
    ComPtr<IDXGIFactory2> f; muss(CreateDXGIFactory1(IID_PPV_ARGS(&f)), "DXGI");
    DXGI_SWAP_CHAIN_DESC1 d{}; d.Width = s.b; d.Height = s.h; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1; d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 3; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    ComPtr<IDXGISwapChain1> k; muss(f->CreateSwapChainForHwnd(s.q.Get(), s.w, &d, nullptr, nullptr, &k), "Kette"); k.As(&s.k);
    s.g->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&s.a)); s.g->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, s.a.Get(), nullptr, IID_PPV_ARGS(&s.l)); s.l->Close();
    s.g->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&s.f));
    s.hintergrund(grund, qb, qh);
    WTSRegisterSessionNotification(s.w, 0);

    // Nachgebautes GameInput, wie es das echte Spiel benutzt
    HMODULE gi = LoadLibraryW(L"GameInputRedist.dll"); IGameInput* eingang = nullptr; void (*setze)(int, int, int, int, int) = nullptr;
    if (gi) { reinterpret_cast<HRESULT(WINAPI*)(IGameInput**)>(GetProcAddress(gi, "GameInputCreate"))(&eingang); setze = reinterpret_cast<decltype(setze)>(GetProcAddress(gi, "Setze")); }
    if (!setze) { std::puts("FEHLER: GameInput-Attrappe fehlt"); return 4; }

    g_tabSpiel[0x98 / 8] = reinterpret_cast<void*>(holeSpieler); g_tabWelt[0x68 / 8] = reinterpret_cast<void*>(holeWelt); aufbauen();
    int x = 0, y = 0; UINT letztes = 0;
    bool kreuz = false;  // Spiel zeichnet in jedem Bild sein Fadenkreuz
    bool hinweis = false;  // Spiel zeigt den Text neben dem Mauszeiger
    auto bilder = [&](int z) { while (z-- > 0) { if (hinweis) reinterpret_cast<int(*)(void*, void*, void*, void*)>(tabelleHinweis)(g_hinweisDing, nullptr, nullptr, nullptr); if (kreuz) reinterpret_cast<void(*)(void*, void*, void*, void*, void*, void*)>(tabelleKreuz)(nullptr, nullptr, g_guiMass[0] > 0 ? g_guiKlient : nullptr, nullptr, nullptr, nullptr); letztes = s.bild(); } };
    auto sende = [&](UINT m, WPARAM a = 0, LPARAM b = 0) { SendMessageW(s.w, m, a, b); };
    std::ifstream skript(arg[4]); std::string z;
    while (std::getline(skript, z)) {
        std::istringstream i(z); std::string b; i >> b;
        if (b.empty() || b[0] == '#') continue;
        if (b == "warte") { int m; i >> m; const ULONGLONG t = GetTickCount64(); while (GetTickCount64() - t < static_cast<ULONGLONG>(m)) bilder(1); }
        else if (b == "maus") { i >> x >> y; sende(WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); bilder(1); }
        else if (b == "links") { i >> x >> y; sende(WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); sende(WM_LBUTTONDOWN, 0, MAKELPARAM(x, y)); bilder(2); sende(WM_LBUTTONUP, 0, MAKELPARAM(x, y)); bilder(2); }
        else if (b == "rechts") { i >> x >> y; sende(WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); sende(WM_RBUTTONDOWN, 0, MAKELPARAM(x, y)); bilder(2); sende(WM_RBUTTONUP, 0, MAKELPARAM(x, y)); bilder(2); }
        else if (b == "zieh") { int x2, y2; i >> x >> y >> x2 >> y2; sende(WM_LBUTTONDOWN, 0, MAKELPARAM(x, y)); bilder(2); for (int t = 1; t <= 8; ++t) { sende(WM_MOUSEMOVE, 0, MAKELPARAM(x + (x2 - x) * t / 8, y + (y2 - y) * t / 8)); bilder(1); } sende(WM_LBUTTONUP, 0, MAKELPARAM(x2, y2)); bilder(2); }
        else if (b == "druck" || b == "los") { i >> x >> y; sende(b == "druck" ? WM_LBUTTONDOWN : WM_LBUTTONUP, 0, MAKELPARAM(x, y)); bilder(1); }
        else if (b == "rad") { int r; i >> r; sende(WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<WORD>(static_cast<short>(r * 120)))); bilder(2); }
        else if (b == "runter" || b == "hoch" || b == "taste") {
            int vk; i >> std::hex >> vk; UINT scan = vk == VK_RSHIFT ? 0x36 : vk == VK_LSHIFT ? 0x2A : MapVirtualKeyW(vk, MAPVK_VK_TO_VSC); if (vk == VK_RSHIFT || vk == VK_LSHIFT) vk = VK_SHIFT;
            if (b != "hoch") sende(WM_KEYDOWN, vk, 1 | scan << 16); bilder(1);
            if (b != "runter") sende(WM_KEYUP, vk, static_cast<LPARAM>(0xC0000001u | scan << 16)); bilder(1);
        }
        else if (b == "text") { std::string t; i >> t; for (char ch : t) sende(WM_CHAR, ch == '|' ? 13 : ch == '~' ? ' ' : static_cast<unsigned char>(ch), 1); bilder(1); }
        else if (b == "groesse") { i >> s.b >> s.h; s.warten(); SetWindowPos(s.w, nullptr, 0, 0, s.b, s.h, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER); muss(s.k->ResizeBuffers(0, s.b, s.h, DXGI_FORMAT_UNKNOWN, 0), "ResizeBuffers"); s.hintergrund(grund, qb, qh); bilder(3); }
        else if (b == "bild") {  // Linien in der Welt zeichnet Minecraft selbst: hier zeigt je ein Kästchen unten links ihre Farbe
            std::string t; i >> t; bilder(1); s.speichern(letztes, t); malRahmen();
            std::fstream datei2(t, std::ios::binary | std::ios::in | std::ios::out); std::string kopf; int br = 0, ho = 0, tief = 0; datei2 >> kopf >> br >> ho >> tief; datei2.get(); const auto ab = static_cast<long long>(datei2.tellg());
            std::vector<std::array<float, 4>> farben; for (auto& v : g_vierecke) { std::array<float, 4> ton; std::memcpy(ton.data(), &v[12], 16); if (std::find(farben.begin(), farben.end(), ton) == farben.end()) farben.push_back(ton); }
            for (size_t nte = 0; datei2 && nte < farben.size() && nte < 40; ++nte) for (int zeile = 1; zeile < 9; ++zeile) { std::string p; for (int stelle = 0; stelle < 24; ++stelle) p += static_cast<char>(static_cast<int>(farben[nte][stelle % 3] * 255 + .5f)); datei2.seekp(ab + 3ll * ((ho - 1 - zeile) * br + 4 + static_cast<int>(nte) * 10)); datei2.write(p.data(), 24); }
        }
        else if (b == "spielbekam") { int soll; i >> soll; std::printf("%s: Spiel bekam %d Eingaben (soll %d)\n", g_spielEreignisse == soll ? "ok" : "FEHLER", g_spielEreignisse, soll); g_spielEreignisse = 0; }
        else if (b == "untensoll") {  // Taste 0|1: hält das Spiel sie für gedrückt? Auf beiden Wegen gleich
            int vk, soll; i >> std::hex >> vk >> soll; bilder(2);
            IGameInputReading* r; eingang->GetCurrentReading(GameInputKindMouse, nullptr, &r); GameInputKeyState t[8]{}; const uint32_t zahl = r->GetKeyState(8, t); bool ueberGi = false;
            for (uint32_t j = 0; j < zahl; ++j) { const int v = t[j].virtualKey; ueberGi = ueberGi || v == vk || (vk == VK_CONTROL && (v == VK_LCONTROL || v == VK_RCONTROL)) || (vk == VK_SHIFT && (v == VK_LSHIFT || v == VK_RSHIFT)); }
            if (vk < 3) { GameInputMouseState ms{}; r->GetMouseState(&ms); ueberGi = (ms.buttons & (vk == 1 ? GameInputMouseLeftButton : GameInputMouseRightButton)) != 0; }
            const bool ok = g_unten[vk] == (soll != 0) && ueberGi == (soll != 0); std::printf("%s: Taste %02X ist %d/%d (soll %d)\n", ok ? "ok" : "FEHLER", vk, g_unten[vk], ueberGi, soll); }
        else if (b == "schliesst") { int soll; i >> soll; std::printf("%s: Spiel sollte %d-mal schliessen (soll %d)\n", g_schliessen == soll ? "ok" : "FEHLER", g_schliessen, soll); }
        else if (b == "gi") { int v[5]; for (int& w : v) i >> w; setze(v[0], v[1], v[2], v[3], v[4]); bilder(1); }  // x y rad knoepfe taste
        else if (b == "gisoll") {  // was das Spiel lesen soll: x y rad knoepfe taste
            int v[5]; for (int& w : v) i >> w;
            IGameInputReading* r; eingang->GetCurrentReading(GameInputKindMouse, nullptr, &r); GameInputMouseState m{}; r->GetMouseState(&m);
            GameInputKeyState t{}; const uint32_t zahl = r->GetKeyCount(), gelesen = r->GetKeyState(1, &t); const int taste = zahl && gelesen ? t.virtualKey : 0;
            // dasselbe über die neue Fassung, die das echte Spiel benutzt
            struct { int knoepfe, orte; long long x, y, ax, ay, rx, ry; } mn{}; void *gn, *rn; static const GUID kNeu{0xbbaa66d2, 0x837a, 0x40f7, {0xa3, 0x03, 0x91, 0x7d, 0x50, 0x09, 0x55, 0xf4}};
            eingang->QueryInterface(kNeu, &gn); (*static_cast<HRESULT(STDMETHODCALLTYPE***)(void*, int, void*, void**)>(gn))[4](gn, 0x20, nullptr, &rn);
            (*static_cast<bool(STDMETHODCALLTYPE***)(void*, void*)>(rn))[14](rn, &mn);
            const bool gleich = mn.knoepfe == v[3] && mn.x == v[0] && mn.y == v[1] && mn.ry == v[2] && (*static_cast<uint32_t(STDMETHODCALLTYPE***)(void*)>(rn))[12](rn) == zahl;
            std::printf("%s: neue Fassung %lld %lld %lld %d, Ort %lld\n", gleich ? "ok" : "FEHLER", mn.x, mn.y, mn.ry, mn.knoepfe, mn.ax);
            const bool ok = m.positionX == v[0] && m.positionY == v[1] && m.wheelY == v[2] && m.buttons == v[3] && taste == v[4] && zahl == gelesen;
            std::printf("%s: GameInput %lld %lld %lld %d %d (soll %s)\n", ok ? "ok" : "FEHLER", m.positionX, m.positionY, m.wheelY, static_cast<int>(m.buttons), taste, z.c_str() + 7);
        }
        else if (b == "spielt") {  // 1 = Spieler läuft herum: Spiel hält den Zeiger fest. Ohne Mod nie ausführen, das träfe die echte Maus
            int an; i >> an; auto* volatile echt = GetProcAddress(GetModuleHandleW(L"user32.dll"), "ClipCursor"); BOOL(WINAPI* volatile jetzt)(const RECT*) = ClipCursor;
            if (reinterpret_cast<void*>(jetzt) == reinterpret_cast<void*>(echt)) { std::puts("FEHLER: ClipCursor nicht umgelenkt"); return 5; }
            const RECT punkt{5, 5, 5, 5}; jetzt(an ? &punkt : nullptr); bilder(2);
        }
        else if (b == "sicht" || b == "hell") {  // Grad oder Helligkeit, die das Spiel bekommt
            float soll, ist[2]{}; i >> soll;
            if (b == "sicht") { reinterpret_cast<float*(*)(void*, float*)>(tabelleSicht)(g_kamera, ist); ist[0] *= 57.29578f; } else ist[0] = reinterpret_cast<float (*)(void*)>(tabelleHell)(nullptr);
            std::printf("%s: %s %.2f (soll %.2f)\n", std::abs(ist[0] - soll) < .06f ? "ok" : "FEHLER", b.c_str(), ist[0], soll);
        }
        else if (b == "ort") {  // x y z Drehung Biom; "ort weg" = keine Welt, "ort kaputt" = Lesen schlägt fehl
            std::string t, name; i >> t; g_inWelt = t != "weg"; static std::string lang;
            setzeFeld<void*>(g_spieler, 0x250, t == "kaputt" ? reinterpret_cast<void*>(16) : g_kaesten[0]); setzeFeld<void*>(g_spieler, 0x258, g_drehung); setzeFeld<void*>(g_spieler, 0x1F0, g_weltDing);
            if (t != "weg" && t != "kaputt") {
                const float ox = std::stof(t); float oy, oz; i >> oy >> oz >> g_drehung[1] >> name; g_kopfDreh[0][0] = g_drehung[1];
                const float qu[]{ox - .3f, oy, oz - .3f, ox + .3f, oy + 1.8f, oz + .3f}; std::memcpy(g_koerper, qu, sizeof qu);
                std::memset(g_biom, 0, sizeof g_biom); setzeFeld<size_t>(g_biom, 0x190 + 8 + 16, name.size()); setzeFeld<size_t>(g_biom, 0x190 + 8 + 24, name.size() > 15 ? 31 : 15);
                if (name.size() > 15) { lang = name; setzeFeld<const char*>(g_biom, 0x198, lang.c_str()); } else std::memcpy(g_biom + 0x198, name.c_str(), name.size());
            }
            for (int mal = 0; mal < 40; ++mal) { float ist[2]; reinterpret_cast<float*(*)(void*, float*)>(tabelleSicht)(g_kamera, ist); bilder(1); }
        }
        else if (b == "felder") i >> g_felderLinks;
        else if (b == "kreativ") i >> g_kreativ;
        else if (b == "kreativsoll") { bool soll; i >> soll; std::printf("%s: Kreativ-Ansicht %d (soll %d)\n", soll == g_kreativ ? "ok" : "FEHLER", g_kreativ, soll); }
        else if (b == "weltart") i >> g_weltArt;
        else if (b == "inventarsoll") { int soll; i >> soll; inventarSoll(soll); }
        else if (b == "textsoll") { int schaden, hoechstens; std::string soll; i >> schaden >> hoechstens >> soll; textSoll(schaden, hoechstens, soll); }
        else if (b == "haus") { int a; i >> a; g_haus = a != 0; }
        else if (b == "wirkt") {  // wirkt <nummer> ...: genau diese Effekte. Erster Stufe II und 1:59, zweiter ohne Ende, dritter 45 s
            int zahl = 0; for (int id; zahl < static_cast<int>(std::size(g_effekt)) && i >> id; ++zahl) { setzeFeld<int>(g_effekt[zahl], 0, id); setzeFeld<int>(g_effekt[zahl], 4, zahl == 1 ? -1 : zahl == 2 ? 900 : 2380); setzeFeld<int>(g_effekt[zahl], 0x20, zahl == 0); } effektListe(zahl);
        }
        else if (b == "dabei") {  // Rüstung, Inventar und Effekte: an, leer, kaputt, "karte kaputt" = karte
            std::string a; i >> a; g_sachenZahl = 0; g_ruestungK = {}; g_handK = {}; g_inventarK = {}; effektListe(0); g_karteKaputt = a == "karte"; setzeFeld<void*>(g_spieler, 0x5F8, a == "kaputt" ? reinterpret_cast<void*>(16) : g_inventarHalter);
            if (a == "an") {
                g_ruestungK.fach[0] = sache("diamond_helmet", 1, 60, 363); g_ruestungK.fach[1] = sache("netherite_chestplate", 1, 540, 592); g_ruestungK.fach[2] = sache("iron_leggings", 1, 190, 225); g_ruestungK.fach[3] = sache("golden_boots", 1, 0, 91);
                g_inventarK.fach[0] = sache("diamond_pickaxe", 1, 561, 1561); g_inventarK.fach[4] = sache("arrow", 64); g_inventarK.fach[20] = sache("arrow", 13); g_inventarK.fach[35] = sache("enchanted_golden_apple", 3); g_handK.fach[1] = sache("totem_of_undying", 1);
                const int e[3][3]{{1, 1670, 1}, {16, 9601, 0}, {12, -1, 0}}; for (int j = 0; j < 3; ++j) { setzeFeld<int>(g_effekt[j], 0, e[j][0]); setzeFeld<int>(g_effekt[j], 4, e[j][1]); setzeFeld<int>(g_effekt[j], 0x20, e[j][2]); } effektListe(3);
            } else if (a == "block") { g_inventarK.fach[0] = sache("oak_planks", 40); g_inventarK.fach[9] = sache("oak_planks", 64); }
        }
        else if (b == "blockart") {  // Name des angesehenen Blocks ohne minecraft:, höchstens 5 Zeichen
            std::string t; i >> t; t = ("minecraft:" + t).substr(0, 15); std::memset(reinterpret_cast<char*>(g_art) + 0xF0, 0, 16);
            std::memcpy(reinterpret_cast<char*>(g_art) + 0xF0, t.data(), t.size()); setzeFeld<size_t>(g_art, 0x100, t.size());
        }
        else if (b == "zeigt") {  // x y z Seite Hoehe; "zeigt weg", "zeigt kaputt"
            std::string t; i >> t; luftAn(); g_zielKaputt = t == "kaputt"; setzeFeld<int>(g_treffer, 0x18, 3); if (t != "weg" && t != "kaputt") { int o[3]{std::stoi(t)}, seite; i >> o[1] >> o[2] >> seite >> g_formHoch; std::memcpy(g_treffer + 0x20, o, 12); g_treffer[0x1C] = static_cast<unsigned char>(seite); setzeFeld<int>(g_treffer, 0x18, 0); } }
        else if (b == "wesen") {  // "wesen x y z breit hoch art [x y z ...]", unsichtbar = art negativ; "wesen weg", "wesen kaputt"
            luftAn();
            std::string t; g_wesenZahl = 1; setzeFeld<void*>(g_topf[2], 0x50, g_wesenInhalt[0]);
            while (i >> t && t != "weg") { if (t == "kaputt") { setzeFeld<void*>(g_topf[2], 0x50, reinterpret_cast<void*>(16)); break; }
                const float wx = std::stof(t); float wy, wz, br, ho; int art; i >> wy >> wz >> br >> ho >> art; const int nr = g_wesenZahl++; const float qu[]{wx - br / 2, wy, wz - br / 2, wx + br / 2, wy + ho, wz + br / 2};
                std::memcpy(g_kaesten[nr], qu, sizeof qu); g_wesenNr[nr] = 0x80000u | static_cast<unsigned>(100 + nr); g_wesenSeite[100 + nr] = 0x80000u | static_cast<unsigned>(nr); g_merkmale[nr][0] = art < 0 ? 1u << 5 : 0; g_arten[nr] = static_cast<unsigned>(std::abs(art)); }
            g_wesenNr[g_wesenZahl] = 0xFFFFFFFF; for (int j : {2, 3, 4, 10}) setzeFeld<void*>(g_topf[j], 0x28, g_wesenNr + g_wesenZahl + 1);  // ein leerer Platz am Ende
        }
        else if (b == "leben") {  // Wesen (ab 1), jetzt, höchstens; "leben kaputt"
            std::string t; i >> t; if (t == "kaputt") setzeFeld<void*>(g_topf[5], 0x50, reinterpret_cast<void*>(16)); else { const int nr = std::stoi(t); float j2, h2; i >> j2 >> h2; setzeFeld<float>(g_lebenListe[nr], 0x7C, j2); setzeFeld<float>(g_lebenListe[nr], 0x78, h2); setzeFeld<void*>(g_wertTeil[nr], 0x20, g_lebenListe[nr] + 0x88); } }
        else if (b == "wer") { std::string t, wer2; i >> t; if (t == "kaputt") setzeFeld<void*>(g_topf[11], 0x50, reinterpret_cast<void*>(16)); else { i >> wer2; kennungSetzen(std::stoi(t), wer2); } }  // Wesen (ab 1), Art
        else if (b == "rolle") {  // Wesen (0 = man selbst), Stelle in der Spielerliste, Rolle; "rolle kaputt"
            std::string t; i >> t; if (t == "kaputt") setzeFeld<void*>(g_topf[9], 0x50, reinterpret_cast<void*>(16)); else { const int nr = std::stoi(t); int wer, r2; i >> wer >> r2; g_einzig[nr] = 1000 + wer; g_rechte[nr][1] = static_cast<unsigned char>(r2); } }
        else if (b == "fremd") { for (int j = 1; j < 128; ++j) g_wesenOrt[j] = 1; }  // alle Wesen in einer anderen Dimension
        else if (b == "entfernt") { for (int j = 1; j < 100; ++j) { g_wesenOrt[j] = 0; g_wegSeite[100 + j] = 0x80000u | static_cast<unsigned>(j); } }  // alle als entfernt markiert
        else if (b == "schlagbar") { int an; i >> an; setzeFeld<int>(g_treffer, 0x18, an ? 1 : 3); }
        else if (b == "hunger") { float h, s2; i >> h >> s2; setzeFeld<float>(g_wertListe[1], 0x7C, h); setzeFeld<float>(g_wertListe[2], 0x7C, s2); }
        else if (b == "spielart") { i >> g_modus[0] ; g_modus[1] = g_modus[0]; }
        else if (b == "hand") { std::string was; i >> was; g_inventarK.fach[0] = was == "leer" ? nullptr : sache(was.c_str(), 5); }
        else if (b == "vsync") { i >> g_vsync; }
        else if (b == "bildzeit") { const ULONGLONG t0 = GetTickCount64(); bilder(40); std::printf("Bildzeit %.1f\n", static_cast<double>(GetTickCount64() - t0) / 40); }  // was das Spiel beim Ausgeben verlangt
        else if (b == "spielsoll") { int vk, soll; i >> std::hex >> vk >> std::dec >> soll; std::printf("%s: Taste %X beim Spiel %d (soll %d)\n", g_unten[vk] == (soll != 0) ? "ok" : "FEHLER", vk, g_unten[vk] ? 1 : 0, soll); }
        else if (b == "spieler") { std::string t; g_kopf.naechster = &g_kopf; g_liste.zahl = 0; Knoten* vor = &g_kopf; while (i >> t) { g_listeKaputt = t == "kaputt"; auto& q = g_leute[g_liste.zahl++]; q.name = t; q.nr = 999 + static_cast<long long>(g_liste.zahl); vor->naechster = &q; q.naechster = &g_kopf; vor = &q; } }
        else if (b == "ansicht") { int a; i >> a >> g_dahinter; wertAnsicht = a; bilder(2); }
        else if (b == "platte") { int an; i >> an; g_platte = an; }
        else if (b == "schaut") { int nr; i >> nr >> g_drehungen[nr][1] >> g_drehungen[nr][0]; g_kopfDreh[nr][0] = g_drehungen[nr][1]; }  // Wesen (ab 1), Drehung, Neigung
        else if (b == "bluete") {  // Name (oder aus), Zahl der Blüten 1 bis 4, Richtung 0 bis 3
            static std::string t; int zahl, dreh; i >> t >> zahl >> dreh; t = "minecraft:" + t; char* wo = reinterpret_cast<char*>(g_art) + 0xF0; std::memset(wo, 0, 16);
            if (t.size() < 16) std::memcpy(wo, t.data(), t.size()); else setzeFeld<const char*>(g_art, 0xF0, t.c_str());
            setzeFeld<size_t>(g_art, 0x100, t.size()); setzeFeld<size_t>(g_art, 0x108, t.size() < 16 ? 15 : 31);
            g_zustandKopf.kind[1] = &g_zustandRichtung; setzeFeld<void*>(g_art, 0x1D8, &g_zustandKopf); for (auto& q : g_block) q.bits = static_cast<unsigned short>((zahl - 1) | dreh << 3);
        }
        else if (b == "treppe") { int an; i >> an; g_treppe = an; }
        else if (b == "rahmensoll") { int soll; i >> soll; bilder(2); const int ist = malRahmen(); std::printf("%s: Minecrafts Rahmen %d (soll %d)\n", ist == soll && !g_stiftFalsch ? "ok" : "FEHLER", ist, soll); }
        else if (b == "striche") {  // was in der Welt gezeichnet wird: je Linie 4 Ecken (relativ zur Kamera) und die Farbe
            std::string datei; i >> datei; bilder(2); malRahmen(); std::ofstream aus(datei); for (auto& v : g_vierecke) { for (float zahl : v) aus << zahl << ' '; aus << '\n'; }
            std::printf("%s: %d Linien\n", g_stiftFalsch ? "FEHLER" : "ok", static_cast<int>(g_vierecke.size()));
        }
        else if (b == "ansichtsoll") { int soll; i >> soll; const int ist = reinterpret_cast<int (*)(void*)>(tabelleAnsicht)(nullptr); std::printf("%s: Ansicht %d (soll %d)\n", ist == soll ? "ok" : "FEHLER", ist, soll); }
        else if (b == "handelsoll") {  // 1 = gesperrter Trade anklickbar, 0 = Minecrafts eigene Antwort, 2 = Ablage nicht lesbar, Minecraft darf trotzdem weiterlaufen
            int soll, ablage = 0; i >> soll; const std::string name = "#trade_toggle_enabled";
            reinterpret_cast<void (*)(void*, const void*, void*)>(tabelleHandel)(nullptr, soll == 2 ? reinterpret_cast<const void*>(16) : &name, &ablage);
            std::printf("%s: Trade %s (soll %d)\n", ablage == (soll == 1 ? 1 : 2) ? "ok" : "FEHLER", ablage == 1 ? "frei" : "gesperrt", soll);
        }
        else if (b == "chatsoll") {  // 1 = Chat ausgeblendet, 0 = Minecrafts eigene Antwort, 2 = Ablage nicht lesbar. Andere Angaben des HUD bleiben immer original
            int soll, ablage = 0, andere[3]{}; i >> soll; const std::string name = "#editor_chat_visible";
            const auto hud = reinterpret_cast<char (*)(void*, void*, unsigned, const void*, void*)>(tabelleHud);
            const bool ja = hud(nullptr, nullptr, 0x01D9C3DB, soll == 2 ? reinterpret_cast<const void*>(16) : &name, &ablage) == 1 && hud(nullptr, nullptr, 0x12345678, &name, andere) == 1;
            std::printf("%s: Chat %s (soll %d)\n", ja && andere[0] == 2 && ablage == (soll == 1 ? 1 : 2) ? "ok" : "FEHLER", ablage == 1 ? "aus" : "original", soll);
        }
        else if (b == "chatort") {  // so weit soll der Chat verschoben sein, in GUI-Punkten
            float dx, dy, a[3]{}; i >> dx >> dy; const std::string name = "#editor_chat_offset";
            reinterpret_cast<char (*)(void*, void*, unsigned, const void*, void*)>(tabelleHud)(nullptr, nullptr, 0x5933E5AC, &name, a);
            std::printf("%s: Chat verschoben %.2f %.2f (soll %.2f %.2f)\n", std::abs(a[1] - dx) < .3f && std::abs(a[2] - dy) < .3f ? "ok" : "FEHLER", a[1], a[2], dx, dy);
        }
        else if (b == "figursoll") { int soll; i >> soll; zaehlFigur = 0; reinterpret_cast<void (*)(void*, void*)>(tabelleFigur)(nullptr, reinterpret_cast<void*>(0x4321)); std::printf("%s: Figur dreht %s\n", zaehlFigur == soll ? "ok" : "FEHLER", zaehlFigur ? "mit" : "nicht mit"); }
        else if (b == "kiste") {  // "kiste name zahl name zahl ...", "kiste weg", "kiste kaputt": Hinweistext einer Shulkerkiste
            std::string was; int zahl, nr = 0; g_kisteKaputt = false; g_kisteText = "Items:";
            while (i >> was) { if (was == "weg") { hinweis = false; break; } if (was == "kaputt") { g_kisteKaputt = true; break; } i >> zahl; auto& kf = g_kisteFach[nr]; kf.tab = g_tabFach; kf.slot[8] = static_cast<unsigned char>(nr); kf.zahl[8] = static_cast<unsigned char>(zahl); kf.name.t = "minecraft:" + was; g_kisteZeiger[nr++] = &kf; g_kisteText += "\n" + was + " x" + std::to_string(zahl); hinweis = true; }
            g_kisteListe = {nullptr, g_kisteZeiger, g_kisteZeiger + nr}; setzeFeld<void*>(g_kisteStapel, 0x10, g_leer); std::string aus;
            if (hinweis || g_kisteKaputt) for (int mal = 0; mal < 4; ++mal) reinterpret_cast<void (*)(void*, const void*, void*, std::string*, bool)>(tabelleKiste)(nullptr, g_kisteStapel, nullptr, &aus, false);
            static std::string ganz; ganz = "\xC2\xA7" "fShulker Box\xC2\xA7r\n" + aus + "\n"; std::memcpy(g_hinweisDing + 0x10, &ganz, sizeof ganz); bilder(3); }
        else if (b == "weltname") { std::string a; int o, u; i >> a >> o >> u; weltName(a, o, u); }
        else if (b == "neigung") i >> g_drehung[0];
        else if (b == "wand") i >> g_wand >> g_boden;
        else if (b == "realm") {  // Zahl, 0 = kein Realm; "realm kaputt" = Lesen schlägt fehl
            std::string a; i >> a; const void* tab = const_cast<void**>(tabelleRealm); std::memcpy(g_hauptobjekt, &tab, 8); setzeFeld<void*>(g_hauptobjekt, 0x1688, a == "kaputt" ? reinterpret_cast<void*>(16) : g_verwaltung);
            setzeFeld<void*>(g_verwaltung, 0x68, g_stand); setzeFeld<int>(g_stand, 0x58, a == "kaputt" ? 1 : std::stoi(a)); g_spiel[0x1D0 / 8] = g_hauptobjekt; }
        else if (b == "strahlkaputt") g_strahlKaputt = true;
        else if (b == "schiebe") { float v[3]; for (float& w : v) i >> w; for (int j = 0; j < 6; ++j) g_koerper[j] += v[j % 3]; }
        else if (b == "kamera") {  // x y z: Kamera steht (auf 0,1 genau) dort gegenüber den Augen. "-" = egal
            kameraFragen(); std::string soll; bool gut = !g_kameraFalsch; const float a[3]{(g_koerper[0] + g_koerper[3]) / 2, g_koerper[1] + 1.62f, (g_koerper[2] + g_koerper[5]) / 2};
            for (int j = 0; j < 3; ++j) { i >> soll; const float w = g_kameraJetzt[j] - a[j]; if (soll == "+") gut &= w > 1; else if (soll != "-") gut &= std::abs(w - std::stof(soll)) < std::max(.1f, std::abs(std::stof(soll)) * .01f); }
            std::printf("%s: Kamera %.2f %.2f %.2f%s (soll %s)\n", gut ? "ok" : "FEHLER", g_kameraJetzt[0] - a[0], g_kameraJetzt[1] - a[1], g_kameraJetzt[2] - a[2], g_kameraFalsch ? " Angaben falsch" : "", z.c_str() + 7); }
        else if (b == "kameraweiter") {  // x: Kamera ist mindestens so weit in Richtung +x von den Augen weg
            kameraFragen(); float soll; i >> soll; const float w = g_kameraJetzt[0] - (g_koerper[0] + g_koerper[3]) / 2; const bool gut = !g_kameraFalsch && w > soll;
            std::printf("%s: Kamera %.2f weit (soll ueber %.2f)\n", gut ? "ok" : "FEHLER", w, soll); }
        else if (b == "laufe") { int m; i >> m; const ULONGLONG t = GetTickCount64(); while (GetTickCount64() - t < static_cast<ULONGLONG>(m)) { float ist[2]; kameraFragen(); reinterpret_cast<float*(*)(void*, float*)>(tabelleSicht)(g_kamera, ist); bilder(1); } }
        else if (b == "biomort") { int v[3]; for (int& w : v) i >> w; const bool ok = !std::memcmp(v, g_biomOrt, sizeof v); std::printf("%s: Biom gefragt bei %d %d %d\n", ok ? "ok" : "FEHLER", g_biomOrt[0], g_biomOrt[1], g_biomOrt[2]); }
        else if (b == "seite") {  // Play-Bildschirm öffnen wie das Spiel: "unser" oder "original" soll kommen, Größe muss zum Inhalt passen
            std::string soll; i >> soll; wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH); std::wstring o = p; o = o.substr(0, o.find_last_of(L'\\')) + L"/data/gui/dist/hbui/index.html";
            WIN32_FILE_ATTRIBUTE_DATA m{}; GetFileAttributesExW(o.c_str(), GetFileExInfoStandard, &m); std::string t(65536, 0); DWORD zahl = 0;
            HANDLE auf = CreateFileW(o.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (auf != INVALID_HANDLE_VALUE) { ReadFile(auf, t.data(), 65536, &zahl, nullptr); CloseHandle(auf); } t.resize(zahl);
            const bool unser = t.find("ohneWerbung=true") != std::string::npos, ganz = zahl > 0 && zahl == m.nFileSizeLow && t.ends_with("</html>") && t.find("@OHNE") == std::string::npos;
            std::printf("%s: Play-Bildschirm ist %s, %lu Zeichen%s\n", ganz && unser == (soll == "unser") ? "ok" : "FEHLER", unser ? "unser" : "original", zahl, ganz ? "" : " UNVOLLSTAENDIG"); }
        else if (b == "kreuz") { std::string t; i >> t; kreuz = t == "an"; bilder(2); }
        else if (b == "guimass") {  // Breite, Höhe von Minecrafts Oberfläche in GUI-Punkten
            i >> g_guiMass[0] >> g_guiMass[1]; std::memcpy(g_guiDaten + 0x50, g_guiMass, 8); g_guiTabelle[0x5F0 / 8] = g_guiAbfrage; g_guiKlient[0] = g_guiTabelle; g_guiKlient[0x678 / 8] = g_guiDaten; bilder(2); }
        else if (b == "kreuzsoll") { std::string t; i >> t; bilder(2); zaehlKreuz = 0; bilder(5); const bool original = zaehlKreuz == 5; std::printf("%s: Fadenkreuz vom %s (soll %s)\n", original == (t == "original") && (original || !zaehlKreuz) ? "ok" : "FEHLER", original ? "Spiel" : "Client", t.c_str()); }
        else if (b == "xmaus") { int nr; i >> nr; sende(WM_XBUTTONDOWN, MAKEWPARAM(0, nr)); bilder(1); sende(WM_XBUTTONUP, MAKEWPARAM(0, nr)); bilder(1); }
        else if (b == "hart") TerminateProcess(GetCurrentProcess(), 1);
        else if (b == "crash") *reinterpret_cast<volatile int*>(8) = 1;
        else { std::printf("unbekannter Befehl %s\n", b.c_str()); return 3; }
    }
    if (s.meldungen) {
        const UINT64 m = s.meldungen->GetNumStoredMessages(); std::printf("DirectX-Meldungen: %llu\n", m);
        for (UINT64 i = 0; i < m && i < 8; ++i) { SIZE_T g = 0; s.meldungen->GetMessageW(i, nullptr, &g); std::vector<char> p(g); auto* t = reinterpret_cast<D3D12_MESSAGE*>(p.data()); s.meldungen->GetMessageW(i, t, &g); std::puts(t->pDescription); }
    }
    s.warten();
    return 0;
}
