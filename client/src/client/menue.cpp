#include "menue.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <map>
#include <mutex>
#include <set>
#include <unordered_map>
#include "../gemeinsam/dateien.h"
#include "eingabe.h"
#include "erzeugt/themen.h"
#include "itembilder.h"
#include "rechner.h"
#include "neustart.h"
#include "overlay.h"
#include "packs.h"
#include "itemtext.h"
#include "klang.h"
#include "shulker.h"
#include "spiel.h"
#include "spielschrift.h"
#include "trims.h"
#include "update.h"
#include "welt.h"
#include "weltrahmen.h"
#include "weltkarte.h"
#include <psapi.h>

using namespace design;
using atlas::Bild;
using eingabe::Art;
using teile::Zustand;

namespace menue {
namespace {

// ---------- Daten ----------
struct Stil {
    int groesse = 100, ecken = 0, deckkraft = 45;
    bool hintergrund = true, schatten = true;
    unsigned farbe = 0xFFFFFF;
    float x = 24, y = 32;
};
constexpr float kMittig = 7000;  // als x: bleibt waagerecht in der Mitte, auch wenn sich die Breite ändert
struct Modul {
    const char *id, *name, *text;
    const Bild &gross, &klein;
    float startY;
    bool an = true, hud = true, riskant = false;  // riskant = auf manchen Servern verboten
    int taste = 0;  // Hotkey an/aus, 0 = keiner
    float startX = 24;
    Stil s{};
    float b = 0, h = 0;  // zuletzt gezeichnete Größe
    float da = 0;        // Einblenden nach dem Einschalten, 0 bis 1
    Stil standard() const { Stil n; n.x = startX; n.y = startY; n.hintergrund = std::string_view(id) != "food"; if (startX == kMittig) { n.deckkraft = 80; n.ecken = 4; } return n; }
};
Modul g_module[]{
    {"fps", "FPS", "Shows your frames per second", atlas::fps, atlas::fps_klein, 32},
    {"cps", "CPS", "Counts your clicks per second", atlas::cps, atlas::cps_klein, 92},
    {"keystrokes", "Keystrokes", "Shows the keys you press", atlas::keys, atlas::keys_klein, 152},
    {"coordinates", "Coordinates", "Shows position, direction and biome", atlas::pos, atlas::pos_klein, 324},
    {"zoom", "Zoom", "Hold a key and zoom with the mouse wheel", atlas::zoom, atlas::zoom_klein, 0, true, false},
    {"fullbright", "Fullbright", "See everything, even in the dark", atlas::licht, atlas::licht_klein, 0, false, false, true},
    {"clock", "Clock", "Shows the time and how long you play", atlas::uhr, atlas::uhr_klein, 404, false, true},
    {"crosshair", "Crosshair", "Draw your own crosshair", atlas::kreuz, atlas::kreuz_klein, 0, false, false},
    {"armor", "Armor", "Shows armor and held item with durability", atlas::panzer, atlas::panzer_klein, 404, false, true, false, 0, 200},
    {"itemcounter", "Item Counter", "Counts items in your inventory", atlas::kiste, atlas::kiste_klein, 324, false, true, false, 0, 420},
    {"effects", "Effects", "Shows potion effects and time left", atlas::trank, atlas::trank_klein, 32, false, true, false, 0, 200},
    {"waypoints", "Waypoints", "Marks places in the world and on the map", atlas::fahne, atlas::fahne_klein, 0, false, false},
    {"minimap", "Minimap", "Map of the surface around you", atlas::karte, atlas::karte_klein, 8, false, true, true, 0, 9000},
    {"freelook", "Freelook", "Look around without turning your body", atlas::frei, atlas::frei_klein, 0, false, false, true},
    {"f3", "F3 Screen", "Position, biome, target block and more", atlas::f3, atlas::f3_klein, 0, false, false},
    {"playerlist", "Player List", "Hold a key to see who is in the world", atlas::liste, atlas::liste_klein, 0, false, false},
    {"outline", "Block Outline", "Colored frame around the block you look at", atlas::rahmen, atlas::rahmen_klein, 0, false, false},
    {"shulker", "Shulker Preview", "Point at a shulker box to see what is inside", atlas::shulker, atlas::shulker_klein, 0, false, false},
    {"freecam", "Freecam", "Fly the camera around, you stay where you are", atlas::flug, atlas::flug_klein, 0, false, false, true},
    {"chunks", "Chunk Borders", "Shows the edges of chunks, F3 + G", atlas::chunk, atlas::chunk_klein, 0, false, false},
    {"hitboxes", "Hitboxes", "Boxes around mobs and players, F3 + B", atlas::kasten, atlas::kasten_klein, 0, false, false, true},
    {"vsync", "Disable VSync", "More FPS, no waiting for your monitor", atlas::vsync, atlas::vsync_klein, 0, false, false},
    {"food", "Food", "Saturation and what your food gives, on your hunger bar", atlas::keule, atlas::keule_klein, 816, false, true, false, 0, 1000},
    {"worldmap", "World Map", "Everything you explored, with waypoints", atlas::globus, atlas::globus_klein, 0, false, false, true},
    {"notes", "Notes", "Write things down, pin them to your screen", atlas::notiz, atlas::notiz_klein, 560, false, true, false, 0, 9000},
    {"mousetweaks", "Mouse Tweaks", "Hold Shift and drag over slots to move items", atlas::zieher, atlas::zieher_klein, 0, false, false, true},
    {"trades", "Locked Trades", "Buy locked villager trades, own worlds and Realms only", atlas::handel, atlas::handel_klein, 0, false, false, true},
    {"durability", "Item Durability", "Shows how much is left when you point at a damaged item", atlas::panzer, atlas::panzer_klein, 0, false, false},
    {"ownname", "Own Name", "See your name above your head in F5", atlas::namen, atlas::namen_klein, 0, false, false},
    {"health", "Health Indicator", "Shows the health of mobs and players you see", atlas::herz, atlas::herz_klein, 0, false, false, true},
    {"togglekeys", "Toggle Keys", "Press once to keep sprinting, sneaking or clicking", atlas::rennen, atlas::rennen_klein, 474, false, true},
    {"quickleave", "Quick Leave", "Press a key twice to leave the world or server", atlas::raus, atlas::raus_klein, 0, false, false},
    {"calculator", "Calculator", "Do the math with your items and coordinates", atlas::rechner, atlas::rechner_klein, 0, false, false},
    {"infobox", "Info Box", "Shows the block, tool, mob or player you look at", atlas::info, atlas::info_klein, 8, false, true, true, 0, kMittig},
    {"chat", "Chat", "Move the chat, make it smaller or hide it with a key", atlas::chat, atlas::chat_klein, 9000, false, true, false, 0, 0},
};
constexpr int kAnzahl = 35, kOrt = 3, kZoom = 4, kHell = 5, kUhr = 6, kKreuz = 7, kRuestung = 8, kZaehler = 9, kEffekte = 10, kWege = 11, kKarte = 12, kFrei = 13, kF3 = 14, kListe = 15, kUmriss = 16, kShulker = 17, kFlug = 18, kChunks = 19, kKaesten = 20, kVsync = 21, kEssen = 22, kWelt = 23, kNotiz = 24, kZieher = 25, kTausch = 26, kHaltText = 27, kIchName = 28, kLeben = 29, kRennen = 30, kRaus = 31, kRechner = 32, kInfo = 33, kChat = 34,
              kAussehen = 35, kMenueTaste = 36, kBesatz = 37, kSicher = 38, kJava = 39, kSpielen = 40, kWerbung = 41, kUpdate = 42, kFeuer = 43, kSchild = 44, kHandel = 45, kEimer = 46, kBeine = 49, kWasser = 47, kLava = 48;
static_assert(std::size(g_module) == kAnzahl);

struct ZoomWerte { int taste = 'C', staerke = 4; bool halten = true, weich = true, ruhig = true; } g_zoom;
struct OrtWerte { bool position = true, richtung = true, biom = true, komma = false, ohneOriginal = false; } g_ortWerte;
struct EffektWerte { bool bilder = false; } g_effektWerte;  // bilder = Symbole in Feldern statt Text
int g_hellStaerke = 100;
struct UhrWerte { bool zeit = true, lang = true, sekunden = false, spielzeit = true; } g_uhr;
struct RuestungWerte { bool teil[4]{true, true, true, true}, hand = true, prozent = true, hoechstens = false, farbig = true, neben = true, feld = true, vollWeg = true, links = false; int wo = 0; } g_ruestung;  // vollWeg = keine Zahl bei 100 %, wo = Zahl beim Nebeneinander: 0 darüber, 1 links, 2 rechts, links = beim Untereinander
constexpr struct { const char *id, *name; } kRuestungTeile[]{{"helm", "Helmet"}, {"brust", "Chestplate"}, {"beine", "Leggings"}, {"schuhe", "Boots"}};
struct Gezaehlt { const char *id, *name; std::vector<const char*> items; bool standard; };
const Gezaehlt kGezaehlt[]{
    {"pfeile", "Arrows", {"arrow"}, true}, {"totems", "Totems", {"totem_of_undying"}, true}, {"aepfel", "Golden Apples", {"golden_apple", "enchanted_golden_apple"}, true},
    {"perlen", "Ender Pearls", {"ender_pearl"}, false}, {"raketen", "Fireworks", {"firework_rocket"}, false}, {"fackeln", "Torches", {"torch"}, false}};
constexpr int kGezaehltZahl = 6;
struct ZaehlerWerte { bool hand = true, null = false, an[kGezaehltZahl]{true, true, true, false, false, false}; } g_zaehler;
struct WegeWerte { int taste = 'J', schnell = 0, groesse = 100, weit = 0; bool name = true, entfernung = true; } g_wege;  // taste öffnet das Fenster, schnell setzt sofort einen Punkt
struct KartenWerte { bool rund = false, drehen = false, ort = true, punkte = true; int bloecke = 48; bool ebene = false; int versatz = 0, hoeher = VK_PRIOR, tiefer = VK_NEXT; } g_karte;
struct FreiWerte { int taste = 'V'; bool halten = true; } g_frei;
struct F3Werte { int taste = VK_F3, groesse = 100; bool allein = true; } g_f3;  // allein = die anderen Anzeigen solange ausblenden
constexpr struct { const char *id, *name; unsigned farbe; } kRollen[]{{"besucher", "Visitor", 0xA6A3A0}, {"mitglied", "Member", 0x10B981}, {"operator", "Operator", 0xEF4444}, {"eigen", "Custom", 0x4F8EFF}};
constexpr unsigned kRollenAlt[]{0xA6A3A0, 0xFFFFFF, 0xFFD84A, 0x00B9E8};  // Standard bis 2.0.2, wird beim Laden durch den neuen ersetzt
struct ListeWerte { int taste = VK_TAB, groesse = 100; bool zahl = true, rollen = true; unsigned farbe[4]{kRollen[0].farbe, kRollen[1].farbe, kRollen[2].farbe, kRollen[3].farbe}; bool welt = true; } g_liste;
struct NamenWerte { int groesse = 100, art = 0; bool hinten = true; unsigned farbe = 0xFFFFFF; } g_namen;
struct LebenWerte { int art = 0, weite = 32, groesse = 100; bool spieler = true, mobs = true, selbst = true, nachLeben = true; unsigned farbe = 0xEF4444, voll = 0x5FD35F, halb = 0xFFD84A, leer = 0xEF4444; } g_leben;  // art: 0 Balken und Zahl, 1 nur Zahl, 2 nur Balken
struct InfoWerte { bool wesen = true, herzen = true, bloecke = true, werkzeug = true; } g_info;
struct UmrissWerte { int dick = 3, deckkraft = 100; unsigned farbe = 0xFFFFFF; bool regenbogen = false; int tempo = 5; } g_umriss;
int g_shulkerGroesse = 100;
struct ChunkWerte { bool gitter = true, nachbarn = true, unten = false; int dick = 2; unsigned farbe = 0xFFD84A; } g_chunks;  // unten = auch unter den Füßen
struct KastenWerte {
    int weite = 32; bool durch = false; unsigned treffer = 0xEF4444;
    struct Gruppe { bool an = true; int dick = 2; unsigned farbe = 0xFFFFFF; bool augen = true, blick = true; } gruppe[7];  // wie kKastenGruppe
    static int nr(const welt::Kasten& q) { return q.eigen ? 0 : q.mensch ? 1 : q.lebt ? 2 : 3 + static_cast<int>(q.sorte); }
    bool dinge() const { return std::any_of(gruppe + 3, gruppe + 7, [](const Gruppe& g) { return g.an; }); }  // irgendetwas außer Spielern und Mobs?
} g_kaesten;
constexpr struct { const char *id, *name; } kKastenGruppe[]{{"self", "Self"}, {"players", "Players"}, {"mobs", "Mobs"}, {"items", "Items"}, {"projectiles", "Projectiles"}, {"orbs", "Experience Orbs"}, {"other", "Other"}};
struct EssenWerte { bool saettigung = true, vorschau = true, zahlen = false; } g_essen;  // liegt immer genau auf Minecrafts Hungerbalken
int g_guiVersatz = 0;  // Minecrafts „GUI Scale“
float guiGroesse(float b, float h) { return std::max(1.f, std::min(std::floor(b / 320), std::floor(h / 240)) + static_cast<float>(g_guiVersatz)); }
struct ChatWerte { int taste = 'H', breite = 100, schrift = 100; } g_chat;  // Breite und Schrift in Prozent, wirken über das Pack nach einem Neustart
bool g_chatWeg = false;  // gerade ausgeblendet, wird nicht gespeichert
struct WeltWerte { int taste = 'M'; bool punkte = true; } g_weltWerte;
struct RechnerStand {
    std::string text, oben;                 // was gerade getippt ist, Rechnung zum Ergebnis
    bool fertig = false, grad = true, verlauf = false;  // fertig = steht ein Ergebnis da
    double speicher = 0; bool gemerkt = false;
    std::vector<std::pair<std::string, std::string>> alt;  // Rechnung, Ergebnis, das neueste zuerst. Nur bis zum Beenden
    float roll = 0, max = 0;
} g_r;
float g_schirmB = 1600, g_schirmH = 900;   // Bildschirm in Einheiten des Menüs, wie ihn die Anzeigen benutzen
int g_editorVon = -1;                       // HUD-Editor von der Seite dieses Moduls aus geöffnet, „Done“ führt dorthin zurück
bool g_miniZieh = false;
int g_notizTaste = 'N', g_rausTaste = VK_END, g_rechnerTaste = 'K';
trims::Stueck g_besatz[4];
struct FlugWerte { int taste = 'G', tempo = 10, weite = 48; bool durch = false, selbst = true; } g_flug;  // durch = auf Servern mit [freecam] durch Blöcke. weite gilt nur auf Servern ohne [freecam]
bool g_flugDurch = false, g_flugWeit = false;  // gelten für den laufenden Flug: durch Blöcke, ohne Grenze
bool g_flugAn = false, g_flugHinweis = false;  // Hinweis schon einmal gezeigt?
bool g_freiAn = false, g_f3An = false, g_listeAn = false;
ULONGLONG g_spielStart = 0;
// Toggle Keys benutzen die Taste, die in Minecraft eingestellt ist. Geht das nicht, steht der Grund dabei
struct Umschalter { const char *id, *name, *an; bool standard, wahl = standard; int taste = 0; std::string grund; } g_umschalter[eingabe::kHalten]{{"rennen", "Sprint", "Sprinting", true}, {"schleichen", "Sneak", "Sneaking", true}, {"angreifen", "Attack / Break", "Attacking", false}, {"benutzen", "Use / Place", "Using", false}};
bool g_umschalterZeigen = true;

// Fadenkreuz: 15 x 15 Punkte, je Reihe eine Zahl, Punkt x = Bit x
constexpr int kPunkte = 15, kMitte = kPunkte / 2;
using Form = std::array<unsigned short, kPunkte>;
Form form(bool (*an)(int, int)) {  // Abstand von der Mitte
    Form f{};
    for (int y = 0; y < kPunkte; ++y) for (int x = 0; x < kPunkte; ++x) if (an(x - kMitte, y - kMitte)) f[static_cast<size_t>(y)] |= static_cast<unsigned short>(1 << x);
    return f;
}
const Form kFormen[]{
    form([](int x, int y) { return (!x && std::abs(y) < 5) || (!y && std::abs(x) < 5); }),                                       // Plus
    form([](int x, int y) { return x * y == 0 && std::abs(x + y) > 1 && std::abs(x + y) < 6; }),                                 // mit Lücke
    form([](int x, int y) { return x * y == 0 && (std::abs(x + y) == 0 || (std::abs(x + y) > 2 && std::abs(x + y) < 7)); }),     // Lücke und Punkt
    form([](int x, int y) { return x * y == 0 && y > -2 && std::abs(x + y) > 1 && std::abs(x + y) < 6; }),                       // T
    form([](int x, int y) { return std::abs(x) < 2 && std::abs(y) < 2 && x * y == 0; }),                                         // Punkt
    form([](int x, int y) { return std::abs(x) == std::abs(y) && std::abs(x) < 5 && x; }),                                       // X
    form([](int x, int y) { const int q = x * x + y * y; return !q || (q > 20 && q < 31); }),                                     // Kreis
    form([](int x, int y) { const int a = std::abs(x), b = std::abs(y); return (!x && !y) || (std::max(a, b) == 5 && std::min(a, b) > 2); }),  // Ecken
};
struct KreuzWerte { Form form = kFormen[0]; int groesse = 3, deckkraft = 100; bool rand = true; unsigned farbe = 0xFFFFFF; int art = 2; bool treffer = false, trefferDurch = false; unsigned trefferFarbe = 0xEF4444; } g_kreuz;  // art: 0 Minecrafts eigenes, 1 durchsichtig (kehrt um, was dahinter ist), 2 voll, treffer = eigene Farbe, solange man jemanden treffen kann
int g_malt = 0;  // im Editor: 1 = Punkte setzen, 2 = löschen, solange die Maustaste gedrückt ist
bool g_zoomt = false, g_serverSicher = false;
bool g_spielen = true, g_ohneWerbung = true;  // Teil „playscreen“, wirkt erst nach einem Neustart
bool g_update = true;  // Teil „update“: nach dem Start auf GitHub nachsehen
packs::Stand g_javaUi = packs::Stand::Fehlt;  // wird beim Öffnen des Menüs neu gelesen
float g_zoomZiel = 1, g_zoomJetzt = 1;

struct Aussehen {
    unsigned farbe = kAkzent;
    int ecken = 0;
    bool bewegung = true, klang = true;
    int laut = 40;  // Lautstärke der Töne, 0 bis 100
    bool feuer = false, schild = false, wasser = false, lava = false, handel = true, eimer = true, beine = true;  // niedriges Feuer, niedriger Schild, klares Wasser, klare Lava
    int taste = VK_RSHIFT;
    int thema = 0;  // Farbthema, Nummer in kThemen
} g_aus;

// Was erst nach einem Neustart wirkt. Vergleich mit dem Stand beim Start: zurückgestellt = kein Neustart nötig
struct Neustart { bool spielen = true, werbung = true, pack = false, ohneOrt = false, ohneEffekte = false, feuer = false, schild = false, wasser = false, lava = false, handel = false, eimer = false, beine = false; int chat = 0, thema = 0; std::string packThema; bool operator==(const Neustart&) const = default; } g_beimStart;
bool g_optionenOffen = false;  // Minecraft-Einstellungen eines Profils warten auf das Beenden
ULONGLONG g_schliessen = 0;    // dann Minecraft schließen

struct Profil { std::string name; json::Wert client, minecraft; bool pack = false; };
constexpr size_t kNameMax = 16, kProfilNameMax = 32;
std::vector<Profil> g_profile;
std::string g_profilAktiv, g_nameNeu;
bool g_mitMinecraft = true;
std::string g_spielProfil;      // Profil, dem die Einstellungen im laufenden Minecraft gehören. Anders als das aktive, solange ein Neustart fehlt
ULONGLONG g_profilNeu = 0;      // dann die Änderungen ins aktive Profil schreiben
int g_name = -1;  // Profil, dessen Name gerade getippt wird
bool g_nameGanz = false;  // der ganze Name ist markiert, der erste Buchstabe ersetzt ihn
int g_mehr = -1;  // Profil, dessen weitere Knöpfe offen sind
int g_frage = 0;  // Knopf, der auf den zweiten Klick wartet
ULONGLONG g_frageBis = 0;

// Waypoints, je Welt (nach ihrem Namen) und Dimension getrennt. Gehören nicht zu den Profilen
struct Punkt { std::string name; int x = 0, y = 0, z = 0, dimension = 0; unsigned farbe = 0xFFFFFF; bool an = true; };
std::vector<Punkt> g_punkte;
json::Wert g_alleWege = json::Wert::neuesObjekt();
std::string g_wegWelt;
bool g_wegDa = false;   // schon in einer Welt gewesen
bool g_punktOrt = false, g_punktNeu = false;  // getippt wird der Ort statt des Namens, der Punkt ist gerade erst entstanden
int g_wkPunkt = -1;     // auf der Weltkarte angeklickter Waypoint
int g_punktName = -1;   // Waypoint, dessen Name gerade getippt wird

// Notizen gelten überall, nicht je Welt
struct Notiz { std::string text; bool fest = false; };
std::vector<Notiz> g_notizen;
int g_notiz = -1;        // wird gerade geschrieben
size_t g_schreib = 0;    // Stelle des Strichs darin
constexpr size_t kNotizMax = 2000;

enum class Szene { Spiel, Editor, Menue, Karte };
enum class Seite { Alle, Hud, Client, Packs, Tasten, Profile };
Szene g_szene = Szene::Spiel;
Seite g_seite = Seite::Alle;
std::string g_spielVersion;  // steht unten im Fenster, seit sie im Hauptmenü ausgeblendet ist
int g_offen = -1;  // geöffnete Einstellungen: Modulnummer, kAussehen oder kMenueTaste
int g_extra = -1;         // eigenes Fenster statt des Menüs: kRechner, kWege oder kNotiz
bool g_extraVon = false;  // von der Einstellungsseite aus geöffnet, Esc führt dorthin zurück, sonst ins Spiel
teile::Verwaltung* g_v;
json::Wert g_einst;
std::mutex g_sperre;
std::atomic<bool> g_bereit{false}, g_neu{false};
bool g_alleAus = false;  // Strg+Umschalt+F12
std::string g_suche;
bool g_sucheAktiv = false;
int* g_taste = nullptr;  // wartet auf eine neue Taste für diesen Wert
float g_roll = 0, g_tEditor = 0, g_tMenue = 0, g_tKarte = 0;
std::string g_wahl;        // aufgeklappte Liste
std::set<std::string> g_auf;  // ausgeklappte Gruppen in den Einstellungen, bis Minecraft zu ist
std::unordered_map<std::string, float> g_gruppeHoch;
unsigned g_grossNr = 0;    // Nummer des großen Bildes, es gehört immer nur einem:
int g_grossVon = 0;        // 1 = Weltkarte, 2 = Rüstung
std::vector<std::uint32_t> g_gross;
struct Meldung { std::string titel, text; const Bild* bild = nullptr; float rest = 0, t = 0, dauer = kMeldung; int an = -1; float schalter = 0; } g_meldung;  // an: 0/1 = mit Schalter, der umspringt

// ---------- Eingabe eines Bildes ----------
struct Maus { float x = 0, y = 0; bool links = false, klick = false, rechts = false; float rad = 0; } m;
Rechteck g_feld;  // sichtbarer Teil einer Liste
bool g_hatFeld = false;
int* g_zieh = nullptr;
int g_punktFarbe = -1;  // Waypoint, dessen Farbrad offen ist
int g_ziehModul = -1;
struct Ecke { int nr = -1; float x = 0, y = 0, b = 0, h = 0, vx = 0, vy = 0; int groesse = 100, schrift = 100; } g_ecke;  // im HUD-Editor an der Ecke gezogen: Stand am Anfang, vx/vy = Abstand der Maus zur Ecke
float g_unten = 0;  // so weit über dem unteren Rand sitzt der Chat, wenn er nicht verschoben ist
float g_ziehX = 0, g_ziehY = 0;

bool ueber(Rechteck r) { return r.drin(m.x, m.y) && (!g_hatFeld || g_feld.drin(m.x, m.y)); }
klang::Ton g_ton = klang::Keiner;  // der wichtigste Ton dieses Bildes
void ton(klang::Ton t) { g_ton = std::max(g_ton, t); }
bool klick(Rechteck r) { if (!m.klick || !ueber(r)) return false; m.klick = false; ton(klang::Klick); return true; }
bool rechts(Rechteck r) { if (!m.rechts || !ueber(r)) return false; m.rechts = false; ton(klang::Klick); return true; }

// ---------- Bewegungen ----------
float g_dt = 0;  // Sekunden seit dem letzten Bild
std::unordered_map<size_t, float> g_lauf;  // je Knopf, Karte oder Schalter der Stand zwischen 0 und 1
size_t lauf(const std::string& name, int art) { return std::hash<std::string>{}(name) * 31 + static_cast<size_t>(art); }
float gleite(size_t nr, bool ziel, float dauer = kZeit) {  // was zum ersten Mal zu sehen ist, steht gleich richtig
    float& v = g_lauf.try_emplace(nr, ziel ? 1.f : 0.f).first->second;
    const float d = g_aus.bewegung ? g_dt / dauer : 10, z = ziel ? 1.f : 0.f;
    return v = v < z ? std::min(z, v + d) : std::max(z, v - d);
}
void folge(float& v, float ziel) { v += (ziel - v) * (g_aus.bewegung ? 1 - std::exp(-g_dt * 18) : 1); if (std::abs(ziel - v) < .5f) v = ziel; }
Farbe misch(Farbe a, Farbe b, float t) { return {std::lerp(a.r, b.r, t), std::lerp(a.g, b.g, t), std::lerp(a.b, b.b, t), std::lerp(a.a, b.a, t)}; }

Farbe akz(float a) { return hex(g_aus.farbe, a); }
Farbe mitDeck(Farbe f, float d) { f.a *= d; return f; }
float ecken() { return static_cast<float>(g_aus.ecken); }
json::Wert kopie() { std::lock_guard s(g_sperre); return g_einst; }

// Was Minecraft nur beim Start liest, kommt als Datei ins Pack: seine Koordinaten im HUD, Feuer und Schild
int g_meldungen = 0;  // Anteil der Breite in Prozent, den Minecrafts Meldungen für die Minimap frei lassen: positiv rechts, negativ links
Zustand zustand(const Modul& q);
// Zeigt die Mod die Effekte, sind Minecrafts eigene Symbole weg, ohne eigenen Schalter. Ist das Modul defekt, kommen sie zurück
bool effekteStattOriginal() { return g_module[kEffekte].an && zustand(g_module[kEffekte]) != Zustand::Defekt; }
int chatMasse() { const bool an = g_module[kChat].an && zustand(g_module[kChat]) != Zustand::Defekt; return an ? g_chat.breite * 1000 + g_chat.schrift : 100100; }
void wuenscheImPack() {
    static int meldungen = -1000, ort = -1, effekte = -1, feuer = -1, schild = -1, klar = -1, handel = -1, eimer = -1, beine = -1, chat = -1;
    if (g_javaUi == packs::Stand::Fehlt) return;
    auto neu = [](int& zuletzt, int soll) { const bool n = zuletzt != soll; zuletzt = soll; return n; };
    if (neu(ort, g_ortWerte.ohneOriginal) && !packs::ohneKoordinaten(g_ortWerte.ohneOriginal)) dateien::log(dateien::datenOrdner(), "Minecrafts Koordinaten: Pack nicht beschreibbar");
    if (neu(effekte, effekteStattOriginal()) && !packs::ohneEffekte(effekteStattOriginal())) dateien::log(dateien::datenOrdner(), "Minecrafts Effekt-Symbole: Pack nicht beschreibbar");
    if (neu(meldungen, g_meldungen) && !packs::meldungenNeben(g_meldungen)) dateien::log(dateien::datenOrdner(), "Meldungen neben der Minimap: Pack nicht beschreibbar");
    if (neu(schild, g_aus.schild) && !packs::niedrigerSchild(g_aus.schild)) dateien::log(dateien::datenOrdner(), "Niedriger Schild: Pack nicht beschreibbar");
    if (neu(handel, g_aus.handel) && !packs::handelVorschau(g_aus.handel)) dateien::log(dateien::datenOrdner(), "Handel: Pack nicht beschreibbar");
    if (neu(eimer, g_aus.eimer) && !packs::loeschfeld(g_aus.eimer)) dateien::log(dateien::datenOrdner(), "Löschfeld: Pack nicht beschreibbar");
    const bool wasser = g_aus.wasser && !g_serverSicher, lava = g_aus.lava && !g_serverSicher;  // ein Vorteil, den Server verbieten können
    if (neu(klar, wasser + 2 * lava)) itembilder::klareSicht(packs::ordner(), wasser, lava);
    if (neu(chat, chatMasse()) && !packs::chatMasse(chat / 1000, chat % 1000)) dateien::log(dateien::datenOrdner(), "Größe des Chats: Pack nicht beschreibbar");
    if (neu(beine, g_aus.beine)) itembilder::beinschwung(packs::ordner(), g_aus.beine);
    if (neu(feuer, g_aus.feuer)) itembilder::niedrigesFeuer(packs::ordner(), g_aus.feuer);
}
void merken() {
    std::lock_guard s(g_sperre);
    for (auto& q : g_module) {
        auto& w = g_einst["teile"][q.id];
        w["an"] = json::Wert(q.an);
        w["taste"] = json::Wert(q.taste);
        if (!q.hud) continue;
        w["groesse"] = json::Wert(q.s.groesse);
        w["ecken"] = json::Wert(q.s.ecken);
        w["deckkraft"] = json::Wert(q.s.deckkraft);
        w["hintergrund"] = json::Wert(q.s.hintergrund);
        w["schatten"] = json::Wert(q.s.schatten);
        w["farbe"] = json::Wert(static_cast<int>(q.s.farbe));
        w["x"] = json::Wert(static_cast<double>(q.s.x));
        w["y"] = json::Wert(static_cast<double>(q.s.y));
    }
    auto& z = g_einst["teile"]["zoom"];
    z["zoomtaste"] = json::Wert(g_zoom.taste);
    z["staerke"] = json::Wert(g_zoom.staerke);
    z["halten"] = json::Wert(g_zoom.halten);
    z["weich"] = json::Wert(g_zoom.weich);
    z["ruhig"] = json::Wert(g_zoom.ruhig);
    auto& o = g_einst["teile"]["coordinates"];
    o["position"] = json::Wert(g_ortWerte.position);
    o["richtung"] = json::Wert(g_ortWerte.richtung);
    o["biom"] = json::Wert(g_ortWerte.biom);
    o["komma"] = json::Wert(g_ortWerte.komma);
    o["ohneOriginal"] = json::Wert(g_ortWerte.ohneOriginal);
    auto& ew = g_einst["teile"]["effects"];
    ew["bilder"] = json::Wert(g_effektWerte.bilder);
    g_einst["teile"]["fullbright"]["staerke"] = json::Wert(g_hellStaerke);
    auto& u = g_einst["teile"]["clock"];
    u["zeit"] = json::Wert(g_uhr.zeit);
    u["lang"] = json::Wert(g_uhr.lang);
    u["sekunden"] = json::Wert(g_uhr.sekunden);
    u["spielzeit"] = json::Wert(g_uhr.spielzeit);
    auto& tk = g_einst["teile"]["togglekeys"];
    for (auto& q : g_umschalter) tk[q.id] = json::Wert(q.wahl);
    tk["zeigen"] = json::Wert(g_umschalterZeigen);
    auto& na = g_einst["teile"]["ownname"];
    na["groesse"] = json::Wert(g_namen.groesse); na["art"] = json::Wert(g_namen.art); na["hinten"] = json::Wert(g_namen.hinten); na["farbe"] = json::Wert(static_cast<int>(g_namen.farbe));
    auto& le = g_einst["teile"]["health"];
    le["art"] = json::Wert(g_leben.art); le["weite"] = json::Wert(g_leben.weite); le["groesse"] = json::Wert(g_leben.groesse);
    le["spieler"] = json::Wert(g_leben.spieler); le["mobs"] = json::Wert(g_leben.mobs); le["selbst"] = json::Wert(g_leben.selbst); le["nachLeben"] = json::Wert(g_leben.nachLeben);
    le["farbe"] = json::Wert(static_cast<int>(g_leben.farbe)); le["voll"] = json::Wert(static_cast<int>(g_leben.voll)); le["halb"] = json::Wert(static_cast<int>(g_leben.halb)); le["leer"] = json::Wert(static_cast<int>(g_leben.leer));
    auto& io = g_einst["teile"]["infobox"];
    io["wesen"] = json::Wert(g_info.wesen); io["herzen"] = json::Wert(g_info.herzen); io["bloecke"] = json::Wert(g_info.bloecke); io["werkzeug"] = json::Wert(g_info.werkzeug);
    auto& ru = g_einst["teile"]["armor"];
    for (int i = 0; i < 4; ++i) ru[kRuestungTeile[i].id] = json::Wert(g_ruestung.teil[i]);
    ru["hand"] = json::Wert(g_ruestung.hand);
    ru["prozent"] = json::Wert(g_ruestung.prozent);
    ru["hoechstens"] = json::Wert(g_ruestung.hoechstens);
    ru["farbig"] = json::Wert(g_ruestung.farbig);
    ru["neben"] = json::Wert(g_ruestung.neben);
    ru["feld"] = json::Wert(g_ruestung.feld);
    ru["vollWeg"] = json::Wert(g_ruestung.vollWeg);
    ru["links"] = json::Wert(g_ruestung.links);
    ru["wo"] = json::Wert(static_cast<double>(g_ruestung.wo));
    auto& n = g_einst["teile"]["itemcounter"];
    n["hand"] = json::Wert(g_zaehler.hand);
    n["null"] = json::Wert(g_zaehler.null);
    for (int i = 0; i < kGezaehltZahl; ++i) n[kGezaehlt[i].id] = json::Wert(g_zaehler.an[i]);
    auto& wp = g_einst["teile"]["waypoints"];
    wp["neutaste"] = json::Wert(g_wege.taste);
    wp["schnelltaste"] = json::Wert(g_wege.schnell);
    wp["groesse"] = json::Wert(g_wege.groesse);
    wp["weit"] = json::Wert(g_wege.weit);
    wp["name"] = json::Wert(g_wege.name);
    wp["entfernung"] = json::Wert(g_wege.entfernung);
    auto& mk = g_einst["teile"]["minimap"];
    mk["rund"] = json::Wert(g_karte.rund);
    mk["drehen"] = json::Wert(g_karte.drehen);
    mk["ort"] = json::Wert(g_karte.ort);
    mk["punkte"] = json::Wert(g_karte.punkte);
    mk["bloecke"] = json::Wert(g_karte.bloecke);
    mk["ebene"] = json::Wert(g_karte.ebene);
    mk["versatz"] = json::Wert(g_karte.versatz);
    mk["hoeher"] = json::Wert(g_karte.hoeher);
    mk["tiefer"] = json::Wert(g_karte.tiefer);
    auto& fl = g_einst["teile"]["freecam"];
    fl["flugtaste"] = json::Wert(g_flug.taste);
    fl["tempo"] = json::Wert(g_flug.tempo);
    fl["weite"] = json::Wert(g_flug.weite);
    fl["durch"] = json::Wert(g_flug.durch);
    fl["selbst"] = json::Wert(g_flug.selbst);
    fl["hinweis"] = json::Wert(g_flugHinweis);
    auto& fr = g_einst["teile"]["freelook"];
    fr["blicktaste"] = json::Wert(g_frei.taste);
    fr["halten"] = json::Wert(g_frei.halten);
    auto& f3 = g_einst["teile"]["f3"];
    f3["zeigtaste"] = json::Wert(g_f3.taste);
    f3["groesse"] = json::Wert(g_f3.groesse);
    f3["allein"] = json::Wert(g_f3.allein);
    auto& li = g_einst["teile"]["playerlist"];
    li["zeigtaste"] = json::Wert(g_liste.taste);
    li["groesse"] = json::Wert(g_liste.groesse);
    li["zahl"] = json::Wert(g_liste.zahl);
    li["rollen"] = json::Wert(g_liste.rollen);
    li["welt"] = json::Wert(g_liste.welt);
    for (int i = 0; i < 4; ++i) li[kRollen[i].id] = json::Wert(static_cast<int>(g_liste.farbe[i]));
    auto& um = g_einst["teile"]["outline"];
    um["dick"] = json::Wert(g_umriss.dick);
    um["deckkraft"] = json::Wert(g_umriss.deckkraft);
    um["farbe"] = json::Wert(static_cast<int>(g_umriss.farbe));
    um["regenbogen"] = json::Wert(g_umriss.regenbogen);
    um["tempo"] = json::Wert(g_umriss.tempo);
    g_einst["teile"]["shulker"]["groesse"] = json::Wert(g_shulkerGroesse);
    auto& ch = g_einst["teile"]["chunks"];
    ch["gitter"] = json::Wert(g_chunks.gitter);
    ch["nachbarn"] = json::Wert(g_chunks.nachbarn);
    ch["unten"] = json::Wert(g_chunks.unten);
    ch["dick"] = json::Wert(g_chunks.dick);
    ch["farbe"] = json::Wert(static_cast<int>(g_chunks.farbe));
    auto& ka = g_einst["teile"]["hitboxes"];
    ka["weite"] = json::Wert(g_kaesten.weite);
    ka["durch"] = json::Wert(g_kaesten.durch);
    for (int i = 0; i < 7; ++i) {
        auto& gr = ka[kKastenGruppe[i].id];
        if (i < 3) { gr["augen"] = json::Wert(g_kaesten.gruppe[i].augen); gr["blick"] = json::Wert(g_kaesten.gruppe[i].blick); }
        gr["an"] = json::Wert(g_kaesten.gruppe[i].an); gr["dick"] = json::Wert(g_kaesten.gruppe[i].dick); gr["farbe"] = json::Wert(static_cast<int>(g_kaesten.gruppe[i].farbe));
    }
    ka["treffer"] = json::Wert(static_cast<int>(g_kaesten.treffer));
    auto& es = g_einst["teile"]["food"];
    es["saettigung"] = json::Wert(g_essen.saettigung);
    es["vorschau"] = json::Wert(g_essen.vorschau);
    es["zahlen"] = json::Wert(g_essen.zahlen);
    auto& wk = g_einst["teile"]["worldmap"];
    wk["kartentaste"] = json::Wert(g_weltWerte.taste);
    wk["punkte"] = json::Wert(g_weltWerte.punkte);
    g_einst["teile"]["calculator"]["rechnertaste"] = json::Wert(g_rechnerTaste);
    g_einst["teile"]["quickleave"]["raustaste"] = json::Wert(g_rausTaste);
    auto& chatJson = g_einst["teile"]["chat"];
    chatJson["chattaste"] = json::Wert(g_chat.taste);
    chatJson["breite"] = json::Wert(g_chat.breite);
    chatJson["schrift"] = json::Wert(g_chat.schrift);
    g_einst["teile"]["notes"]["notiztaste"] = json::Wert(g_notizTaste);
    for (int i = 0; i < 4; ++i) g_einst["teile"]["trims"][kRuestungTeile[i].id] = json::Wert(g_besatz[i].material * 10000 + g_besatz[i].muster * 100 + g_besatz[i].farbe);
    auto& k = g_einst["teile"]["crosshair"];
    std::string punkte;
    for (unsigned r : g_kreuz.form) { char b[8]; std::snprintf(b, sizeof b, "%04x", r); punkte += b; }
    k["form"] = json::Wert(punkte);
    k["groesse"] = json::Wert(g_kreuz.groesse);
    k["deckkraft"] = json::Wert(g_kreuz.deckkraft);
    k["rand"] = json::Wert(g_kreuz.rand);
    k["farbe"] = json::Wert(static_cast<int>(g_kreuz.farbe));
    k["art"] = json::Wert(g_kreuz.art);
    k["treffer"] = json::Wert(g_kreuz.treffer);
    k["trefferdurchsichtig"] = json::Wert(g_kreuz.trefferDurch);
    k["trefferfarbe"] = json::Wert(static_cast<int>(g_kreuz.trefferFarbe));
    g_einst["serverSicher"] = json::Wert(g_serverSicher);
    wuenscheImPack();
    auto& p = g_einst["teile"]["playscreen"];
    p["an"] = json::Wert(g_spielen);
    p["ohneWerbung"] = json::Wert(g_ohneWerbung);
    g_einst["teile"]["update"]["an"] = json::Wert(g_update);
    g_einst["meldungen"] = json::Wert(g_meldungen);
    auto& a = g_einst["aussehen"];
    a["farbe"] = json::Wert(static_cast<int>(g_aus.farbe));
    a["handel"] = json::Wert(g_aus.handel);
    a["eimer"] = json::Wert(g_aus.eimer);
    a["ecken"] = json::Wert(g_aus.ecken);
    a["bewegung"] = json::Wert(g_aus.bewegung);
    a["klang"] = json::Wert(g_aus.klang);
    a["laut"] = json::Wert(g_aus.laut);
    a["feuer"] = json::Wert(g_aus.feuer);
    a["schild"] = json::Wert(g_aus.schild);
    a["beine"] = json::Wert(g_aus.beine);
    a["wasser"] = json::Wert(g_aus.wasser);
    a["lava"] = json::Wert(g_aus.lava);
    a["taste"] = json::Wert(g_aus.taste);
    a["thema"] = json::Wert(kThemen[g_aus.thema].id);
    g_neu = true;
    g_profilNeu = GetTickCount64() + 800;
}
void melde(const std::string& titel, const std::string& text, const Bild* b, int an = -1) { g_meldung = {titel, text, b, kMeldung, std::min(g_meldung.t, .35f), kMeldung, an, an == 1 ? 0.f : 1.f}; }  // rutscht auch dann herein, wenn noch eine alte dasteht
Zustand zustand(const Modul& q) { return g_v->zustand(q.id); }
std::string defektGrund(const char* id) {
    for (auto& t : g_v->liste()) if (t.name == id && t.zustand == Zustand::Defekt) return t.grund.empty() ? "unknown reason" : t.grund;
    return "";
}

void schalte(Modul& q) {
    if (q.riskant && g_serverSicher && zustand(q) != Zustand::An) { melde(q.name, "Blocked by Server Safe", &q.klein); ton(klang::Fehler); return; }
    q.an = zustand(q) != Zustand::An;
    merken();
    const json::Wert e = kopie();
    if (zustand(q) == Zustand::Defekt) g_v->neuVersuchen(q.id, e);
    else g_v->schalten(q.id, q.an, e);
    const auto z = zustand(q);
    const bool original = &q == &g_module[kEffekte] && g_javaUi == packs::Stand::An;  // Minecrafts eigene Symbole ändern sich erst beim Neustart
    melde(q.name, z == Zustand::An ? std::string(original ? "On, original icons hide after a restart" : "Enabled") : z == Zustand::Aus ? original ? "Off, original icons return after a restart" : "Disabled" : "Broken: " + defektGrund(q.id), &q.klein, z == Zustand::Defekt ? -1 : z == Zustand::An);
    ton(z == Zustand::An ? klang::An : z == Zustand::Aus ? klang::Aus : klang::Fehler);
}
void serverSicher() {
    g_serverSicher = !g_serverSicher;
    if (g_serverSicher) for (auto& q : g_module) if (q.riskant && zustand(q) == Zustand::An) schalte(q);
    merken();
    melde("Server Safe", g_serverSicher ? "Risky modules are off" : "Disabled", &atlas::schild_klein, g_serverSicher);
    ton(g_serverSicher ? klang::An : klang::Aus);
}
void javaUi() {
    std::string grund;
    const bool an = g_javaUi != packs::Stand::An;
    const bool ok = packs::schalten(an, kThemen[g_aus.thema].id, grund);
    g_javaUi = packs::stand();
    g_profilNeu = GetTickCount64() + 800;
    melde("Basalt UI", ok ? an ? "On after a restart" : "Off after a restart" : grund, &atlas::java_klein, ok ? an : -1);
    ton(!ok ? klang::Fehler : an ? klang::An : klang::Aus);
}
// Defektes Teil „playscreen“: neu prüfen. Die Seite ist schon geladen, deshalb sieht man es erst nach einem Neustart.
void spielenNeu() {
    g_v->neuVersuchen("playscreen", g_einst);
    const std::string g = defektGrund("playscreen");
    melde("Play Screen", g.empty() ? "On after a restart" : "Broken: " + g, &atlas::palette_klein);
}
void updatePruefung() {
    g_update = g_v->zustand("update") != Zustand::An;
    merken();
    const json::Wert e = kopie();
    if (g_v->zustand("update") == Zustand::Defekt) g_v->neuVersuchen("update", e);
    else g_v->schalten("update", g_update, e);
    const std::string g = defektGrund("update");
    melde("Update Check", !g.empty() ? "Broken: " + g : g_update ? "Enabled" : "Disabled", &atlas::info_klein, g.empty() ? g_update : -1);
    ton(!g.empty() ? klang::Fehler : g_update ? klang::An : klang::Aus);
}
// Neuere Version, solange die Prüfung an ist
std::string updateDa() { return g_update ? update::gefunden() : ""; }
void nachNeustart(bool& wert, const char* name, const Bild& b) {
    wert = !wert;
    merken();
    melde(name, wert ? "On after a restart" : "Off after a restart", &b, wert);
    ton(wert ? klang::An : klang::Aus);
}
Neustart neustartStand() {
    const bool an = g_javaUi == packs::Stand::An;
    return {g_spielen, g_ohneWerbung, an, an && g_ortWerte.ohneOriginal, an && effekteStattOriginal(), an && g_aus.feuer, an && g_aus.schild, an && g_aus.wasser && !g_serverSicher, an && g_aus.lava && !g_serverSicher, an && g_aus.handel, an && g_aus.eimer, an && g_aus.beine, an ? chatMasse() : 0, g_aus.thema, an ? kThemen[g_aus.thema].id : ""};
}
bool neustartNoetig() { return g_optionenOffen || neustartStand() != g_beimStart; }
void setzeThema(int nr) {
    g_aus.thema = nr;
    g_marken[2] = kThemen[nr].marke; g_marken[3] = kThemen[nr].markeDunkel;
    g_aus.farbe = kThemen[nr].akzent;
    merken();
    std::string grund;
    if (g_javaUi == packs::Stand::An && !packs::schalten(true, kThemen[nr].id, grund)) melde("Theme", grund, &atlas::palette_klein);
}
// Knöpfe, die etwas überschreiben oder schließen, brauchen einen zweiten Klick
bool gefragt(int nr) { return g_frage == nr && GetTickCount64() < g_frageBis; }
bool sicher(int nr) {
    if (gefragt(nr)) { g_frage = 0; return true; }
    g_frage = nr; g_frageBis = GetTickCount64() + 4000;
    return false;
}
void profilNachfuehren(bool minecraft);
void neuStarten() {
    std::string grund;
    profilNachfuehren(true);
    if (!neustart::starten(grund)) { melde("Restart", "Not possible: " + grund, &atlas::info_klein); return; }
    g_schliessen = GetTickCount64() + 1200;  // vorher werden noch die Einstellungen gespeichert
}

// ---------- Profile ----------
std::wstring profilDatei() { return dateien::datenOrdner() + L"\\profile.json"; }
void profileSpeichern() {
    json::Wert w = json::Wert::neuesObjekt();
    w["aktiv"] = json::Wert(g_profilAktiv);
    w["mitMinecraft"] = json::Wert(g_mitMinecraft);
    w["liste"].art = json::Wert::Liste;
    for (auto& p : g_profile) {
        json::Wert e = json::Wert::neuesObjekt();
        e["name"] = json::Wert(p.name); e["client"] = p.client; e["minecraft"] = p.minecraft; e["basaltUi"] = json::Wert(p.pack);
        w["liste"].liste.push_back(e);
    }
    json::Wert alt;
    const std::wstring d = profilDatei();
    if (dateien::jsonLesen(d, alt)) CopyFileW(d.c_str(), (d + L".sicherung").c_str(), FALSE);
    if (!dateien::jsonSchreiben(d, w)) melde("Profiles", "Could not be saved", &atlas::info_klein);
}
void profileLaden() {
    json::Wert w;
    const std::wstring d = profilDatei();
    if (!dateien::jsonLesen(d, w) && !dateien::jsonLesen(d + L".sicherung", w)) return;
    g_profilAktiv = w.text("aktiv");
    g_mitMinecraft = w.wahr("mitMinecraft", true);
    if (auto* l = w.finde("liste")) for (auto& e : l->liste) {
        const json::Wert *c = e.finde("client"), *o = e.finde("minecraft");
        if (!c || c->art != json::Wert::Objekt || e.text("name").empty()) continue;
        g_profile.push_back({e.text("name"), *c, o && o->art == json::Wert::Objekt ? *o : json::Wert::neuesObjekt(), e.wahr("basaltUi")});
    }
}
Profil* profilNamens(const std::string& name) {
    for (auto& p : g_profile) if (p.name == name) return &p;
    return nullptr;
}
std::string alsText(const json::Wert& w) { std::string s; json::schreiben(w, s); return s; }
json::Wert jetzigerClient() {
    const json::Wert e = kopie();
    json::Wert c = json::Wert::neuesObjekt();
    for (auto* k : {"teile", "aussehen", "serverSicher"}) if (auto* v = e.finde(k)) c[k] = *v;
    return c;
}
// Schreibt alle Änderungen ins aktive Profil. Minecrafts eigene Einstellungen nur, wenn sie auch wirklich zu diesem Profil gehören
void profilNachfuehren(bool minecraft) {
    g_profilNeu = 0;
    bool neu = false;
    if (Profil* p = g_profilAktiv.empty() ? nullptr : profilNamens(g_profilAktiv)) {
        json::Wert c = jetzigerClient();
        const bool pack = g_javaUi == packs::Stand::Fehlt ? p->pack : g_javaUi == packs::Stand::An;
        neu = pack != p->pack || alsText(c) != alsText(p->client);
        p->client = std::move(c); p->pack = pack;
    }
    if (Profil* p = minecraft && g_mitMinecraft && !g_spielProfil.empty() ? profilNamens(g_spielProfil) : nullptr)
        if (json::Wert o = neustart::optionen(); !o.objekt.empty() && alsText(o) != alsText(p->minecraft)) { p->minecraft = std::move(o); neu = true; }
    if (neu) profileSpeichern();
}
// Minecraft-Einstellungen des Profils beim nächsten Beenden eintragen, falls sie anders sind
bool minecraftAnwenden(Profil& p, std::string& grund) {
    g_optionenOffen = g_mitMinecraft && p.name != g_spielProfil && neustart::anders(p.minecraft);
    const bool ok = neustart::vormerken(g_optionenOffen ? p.minecraft : json::Wert::neuesObjekt(), g_spielProfil, grund);
    if (!ok) g_optionenOffen = false;
    else if (!g_optionenOffen) {
        g_spielProfil = p.name;
        if (g_mitMinecraft) if (json::Wert o = neustart::optionen(); !o.objekt.empty()) p.minecraft = std::move(o);
    }
    return ok;
}
void einlesen(const json::Wert& e);
void aktivieren(Profil& p) {
    profilNachfuehren(true);  // erst das alte Profil fertig speichern
    g_profilAktiv = p.name;
    json::Wert e = kopie();
    for (auto& [k, v] : p.client.objekt) e[k] = v;
    einlesen(e);
    { std::lock_guard s(g_sperre); g_einst = e; }
    merken();
    const json::Wert neu = kopie();
    for (auto& q : g_module) if (const Zustand z = zustand(q); z != Zustand::Defekt && (z == Zustand::An) != q.an) g_v->schalten(q.id, q.an, neu);
    if (const Zustand z = g_v->zustand("update"); z != Zustand::Defekt && (z == Zustand::An) != g_update) g_v->schalten("update", g_update, neu);
    std::string grund;
    bool ok = true;
    if (g_javaUi != packs::Stand::Fehlt) { ok = packs::schalten(p.pack, kThemen[g_aus.thema].id, grund); g_javaUi = packs::stand(); }
    ok = minecraftAnwenden(p, grund) && ok;
    profileSpeichern();
    melde(p.name, !ok ? "Not complete: " + grund : neustartNoetig() ? "Active, restart for the rest" : "Active", &atlas::profil_klein);
}
void deaktivieren() {  // alles bleibt eingestellt, nur wird nichts mehr in ein Profil gespeichert
    profilNachfuehren(true);
    std::string grund;
    neustart::vormerken(json::Wert::neuesObjekt(), "", grund);
    g_optionenOffen = false;
    g_spielProfil.clear();
    melde(g_profilAktiv, "Off, your settings stay", &atlas::profil_klein);
    g_profilAktiv.clear();
    profileSpeichern();
}
void umbenennen(int i) { g_name = i; g_nameNeu = g_profile[static_cast<size_t>(i)].name; g_nameGanz = true; }
void nameFertig(bool nehmen) {
    if (g_name < 0) return;
    Profil& p = g_profile[static_cast<size_t>(g_name)];
    while (!g_nameNeu.empty() && g_nameNeu.back() == ' ') g_nameNeu.pop_back();
    const bool frei = std::none_of(g_profile.begin(), g_profile.end(), [&](const Profil& q) { return &q != &p && q.name == g_nameNeu; });
    if (nehmen && !g_nameNeu.empty() && frei && g_nameNeu != p.name) {
        if (g_profilAktiv == p.name) g_profilAktiv = g_nameNeu;
        const bool spiel = g_spielProfil == p.name;
        if (spiel) g_spielProfil = g_nameNeu;
        p.name = g_nameNeu;
        profileSpeichern();
        // Der wartende Helfer kennt noch den alten Namen
        if (Profil* a = spiel && g_optionenOffen ? profilNamens(g_profilAktiv) : nullptr) { std::string grund; minecraftAnwenden(*a, grund); }
    } else if (nehmen && !frei) melde("Profiles", "This name is already used", &atlas::info_klein);
    g_name = -1;
}
std::wstring wegeDatei() { return dateien::datenOrdner() + L"\\waypoints.json"; }
void wegeLaden() {
    const std::wstring d = wegeDatei();
    if (!dateien::jsonLesen(d, g_alleWege) && !dateien::jsonLesen(d + L".sicherung", g_alleWege)) g_alleWege = json::Wert::neuesObjekt();
}
void wegeSpeichern() {
    json::Wert liste;
    liste.art = json::Wert::Liste;
    for (auto& q : g_punkte) {
        json::Wert e = json::Wert::neuesObjekt();
        e["name"] = json::Wert(q.name); e["x"] = json::Wert(q.x); e["y"] = json::Wert(q.y); e["z"] = json::Wert(q.z);
        e["dimension"] = json::Wert(q.dimension); e["farbe"] = json::Wert(static_cast<int>(q.farbe)); e["an"] = json::Wert(q.an);
        liste.liste.push_back(e);
    }
    g_alleWege["welten"][g_wegWelt] = liste;
    json::Wert alt;
    const std::wstring d = wegeDatei();
    if (dateien::jsonLesen(d, alt)) CopyFileW(d.c_str(), (d + L".sicherung").c_str(), FALSE);
    if (!dateien::jsonSchreiben(d, g_alleWege)) melde("Waypoints", "Could not be saved", &atlas::fahne_klein);
}
// Andere Welt betreten: ihre Punkte holen
void wegeWelt(const welt::Blick& b) {
    if (g_wegDa && b.welt == g_wegWelt) return;
    g_wegDa = true; g_wegWelt = b.welt; g_punktName = -1; g_wkPunkt = -1;
    g_punkte.clear();
    const json::Wert *w = g_alleWege.finde("welten"), *l = w ? w->finde(g_wegWelt) : nullptr;
    if (l) for (auto& e : l->liste)
        g_punkte.push_back({e.text("name", "Waypoint"), e.zahl("x"), e.zahl("y"), e.zahl("z"), std::clamp(e.zahl("dimension"), 0, 2), static_cast<unsigned>(e.zahl("farbe", 0xFFFFFF)) & 0xFFFFFF, e.wahr("an", true)});
}
constexpr unsigned kPunktFarben[]{0xEF4444, 0x4F8EFF, 0x10B981, 0xFFD84A, 0xEC4899, 0x00B9E8, 0xF97316, 0x9C5FFF, 0xFFFFFF};
bool punktHinzu(const int* wo = nullptr, bool still = false) {  // ohne Angabe dort, wo man steht
    welt::Blick b;
    std::string grund;
    bool da = false;
    if (!teile::geschuetzt([&] { da = welt::blick(b); }, grund) || !da) { melde("Waypoints", "Join a world first", &atlas::fahne_klein); return false; }
    wegeWelt(b);
    Punkt q;
    for (int i = 1;; ++i) { q.name = "Waypoint " + std::to_string(i); if (std::none_of(g_punkte.begin(), g_punkte.end(), [&](const Punkt& a) { return a.name == q.name; })) break; }
    q.x = static_cast<int>(std::floor(b.x)); q.y = static_cast<int>(std::floor(b.y - 1.61f)); q.z = static_cast<int>(std::floor(b.z));
    if (wo) { q.x = wo[0]; q.y = wo[1]; q.z = wo[2]; }
    q.dimension = b.dimension; q.farbe = kPunktFarben[g_punkte.size() % std::size(kPunktFarben)];
    g_punkte.insert(g_punkte.begin(), q);
    g_punktFarbe = -1;
    wegeSpeichern();
    if (!still) melde(q.name, "Saved at " + std::to_string(q.x) + " " + std::to_string(q.y) + " " + std::to_string(q.z), &atlas::fahne_klein);
    return true;
}
bool tippt() { return g_name >= 0 || g_punktName >= 0; }
void punktUmbenennen(int i) { g_punktName = i; g_punktOrt = g_punktNeu = false; g_nameNeu = g_punkte[static_cast<size_t>(i)].name; g_nameGanz = true; }
std::string punktOrtText(const Punkt& q) { return std::to_string(q.x) + " " + std::to_string(q.y) + " " + std::to_string(q.z); }
void punktOrtTippen(int i, bool neu) { g_punktName = i; g_punktOrt = true; g_punktNeu = neu; g_nameNeu = punktOrtText(g_punkte[static_cast<size_t>(i)]); g_nameGanz = true; }
// „X Y Z“ oder „X Z“, auch mit Kommas
bool ortLesen(std::string s, Punkt& q) {
    for (char& c : s) if (c == ',' || c == ';' || c == '/') c = ' ';
    int a[3]{}, n = 0;
    for (const char* z = s.c_str();;) {
        while (*z == ' ') ++z;
        if (!*z) break;
        char* ende = nullptr;
        const long wert = std::strtol(z, &ende, 10);
        if (ende == z || n == 3) return false;
        a[n++] = static_cast<int>(std::clamp(wert, -99999999L, 99999999L)); z = ende;
    }
    if (n < 2) return false;
    const int y = n == 3 ? a[1] : q.y, z = n == 3 ? a[2] : a[1];
    if (std::abs(a[0]) > 30000000 || std::abs(z) > 30000000 || std::abs(y) > 1000) return false;
    q.x = a[0]; q.y = y; q.z = z;
    return true;
}
void punktNameFertig(bool nehmen) {
    if (g_punktName < 0) return;
    const int i = std::exchange(g_punktName, -1);
    while (!g_nameNeu.empty() && g_nameNeu.back() == ' ') g_nameNeu.pop_back();
    auto& q = g_punkte[static_cast<size_t>(i)];
    if (!g_punktOrt) { if (nehmen && !g_nameNeu.empty() && q.name != g_nameNeu) { q.name = g_nameNeu; wegeSpeichern(); } return; }
    const bool gut = nehmen && ortLesen(g_nameNeu, q);
    if (gut) wegeSpeichern();
    else if (nehmen) melde("Waypoints", "Type X Y Z, like 100 64 -200", &atlas::fahne_klein);
    if (g_punktNeu && gut) melde(q.name, "Saved at " + punktOrtText(q), &atlas::fahne_klein);
    if (g_punktNeu && !gut) { g_punktFarbe = -1; g_punkte.erase(g_punkte.begin() + i); wegeSpeichern(); }
    g_punktNeu = false;
}
// Beendet das Tippen und sagt, wo Punkt i danach steht: ein neuer ohne gültigen Ort verschwindet wieder
int punktFertigUnd(int i) {
    const int getippt = g_punktName;
    const size_t vorher = g_punkte.size();
    punktNameFertig(true);
    return g_punkte.size() == vorher ? i : i == getippt ? -1 : i > getippt ? i - 1 : i;
}
std::wstring notizDatei() { return dateien::datenOrdner() + L"\\notes.json"; }
void notizenLaden() {
    json::Wert w;
    const std::wstring d = notizDatei();
    if (!dateien::jsonLesen(d, w) && !dateien::jsonLesen(d + L".sicherung", w)) return;
    if (auto* l = w.finde("liste")) for (auto& e : l->liste) g_notizen.push_back({e.text("text"), e.wahr("fest")});
}
void notizenSpeichern() {
    json::Wert w = json::Wert::neuesObjekt(), alt;
    w["liste"].art = json::Wert::Liste;
    for (auto& n : g_notizen) { json::Wert e = json::Wert::neuesObjekt(); e["text"] = json::Wert(n.text); e["fest"] = json::Wert(n.fest); w["liste"].liste.push_back(e); }
    const std::wstring d = notizDatei();
    if (dateien::jsonLesen(d, alt)) CopyFileW(d.c_str(), (d + L".sicherung").c_str(), FALSE);
    if (!dateien::jsonSchreiben(d, w)) melde("Notes", "Could not be saved", &atlas::notiz_klein);
}
void notizFertig() {
    if (g_notiz < 0) return;
    const auto i = g_notizen.begin() + std::exchange(g_notiz, -1);
    if (i->text.find_first_not_of(" \n") == std::string::npos) g_notizen.erase(i);
    notizenSpeichern();
}
void geheZu(Szene s) {
    nameFertig(true); punktNameFertig(true); notizFertig();
    if (s == Szene::Spiel && g_profilNeu) profilNachfuehren(false);
    if (s == Szene::Menue && g_szene != s) g_javaUi = packs::stand();
    if ((g_szene == Szene::Spiel) != (s == Szene::Spiel)) ton(s == Szene::Spiel ? klang::Zu : klang::Auf);
    g_szene = s;
    g_taste = nullptr;
    g_sucheAktiv = false;
    g_zieh = nullptr;
    g_malt = 0;
    g_ziehModul = g_ecke.nr = -1; g_miniZieh = false;
    eingabe::offen(s != Szene::Spiel);
}
void geheZu(Seite s) {
    nameFertig(true); punktNameFertig(true); notizFertig(); g_wahl.clear(); g_punktFarbe = -1; g_seite = s; g_offen = g_extra = -1; g_mehr = -1; g_roll = 0; g_suche.clear(); g_sucheAktiv = false; g_taste = nullptr;
    if (g_szene != Szene::Menue) geheZu(Szene::Menue);
}
void oeffne(int nr) {
    g_extra = -1; g_offen = nr; g_roll = 0; g_wahl.clear(); g_punktFarbe = -1; g_sucheAktiv = false; g_taste = nullptr;
    if (g_szene != Szene::Menue) geheZu(Szene::Menue);
}

void extraAuf(int nr, bool von) {
    punktNameFertig(true); oeffne(nr);
    g_extra = nr; g_extraVon = von;
}
void extraZu() {
    punktNameFertig(true); g_wahl.clear(); g_punktFarbe = -1; g_roll = 0;
    if (g_extraVon) g_extra = -1; else geheZu(Szene::Spiel);
}

std::string tastenName(int vk) {
    if (!vk) return "None";
    if (vk == VK_MBUTTON) return "Middle Mouse";
    if (vk == VK_XBUTTON1 || vk == VK_XBUTTON2) return vk == VK_XBUTTON1 ? "Mouse 4" : "Mouse 5";
    if (vk == VK_RSHIFT) return "Right Shift";
    if (vk == VK_LSHIFT) return "Left Shift";
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, static_cast<char>(vk));
    if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Numpad " + std::to_string(vk - VK_NUMPAD0);
    static const struct { int vk; const char* n; } bekannt[]{
        {VK_CONTROL, "Ctrl"}, {VK_SHIFT, "Shift"}, {VK_LCONTROL, "Left Ctrl"}, {VK_RCONTROL, "Right Ctrl"}, {VK_MENU, "Alt"}, {VK_SPACE, "Space"}, {VK_RETURN, "Enter"}, {VK_TAB, "Tab"},
        {VK_BACK, "Backspace"}, {VK_CAPITAL, "Caps Lock"}, {VK_INSERT, "Insert"}, {VK_DELETE, "Delete"}, {VK_HOME, "Home"}, {VK_END, "End"},
        {VK_PRIOR, "Page Up"}, {VK_NEXT, "Page Down"}, {VK_LEFT, "Left"}, {VK_RIGHT, "Right"}, {VK_UP, "Up"}, {VK_DOWN, "Down"},
        {VK_PAUSE, "Pause"}, {VK_SCROLL, "Scroll Lock"}, {VK_NUMLOCK, "Num Lock"}, {VK_APPS, "Menu"}};
    for (auto& k : bekannt) if (k.vk == vk) return k.n;
    UINT scan = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    wchar_t w[64]; char b[200];
    if (!GetKeyNameTextW(scan << 16, w, 64) || !WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, nullptr, nullptr)) return "Key " + std::to_string(vk);
    return b;
}

// ---------- Bausteine ----------
bool knopf(Leinwand& l, const std::string& s, Rechteck r, float mal = 2) {
    const float t = gleite(lauf(s, 1 + static_cast<int>(r.x)), ueber(r), kZeit * .6f);
    l.platte(r, akz(std::lerp(kKnopf, kKnopfHover, t)), false, false, ecken());
    if (t > 0) l.flaeche(r, {}, grau(1, t), kRahmen, ecken());
    mitte(l, s, r, true, mal, kText);
    return klick(r);
}

// ---------- HUD-Module ----------
void kasten(Leinwand& l, Modul& q, float b, float h) {
    q.b = b; q.h = h;
    if (q.s.hintergrund) l.flaeche({0, 0, b, h}, grau(0, q.s.deckkraft / 100.f), {}, 0, static_cast<float>(q.s.ecken));
}
void hudText(Leinwand& l, Modul& q, const std::string& s, const std::string& breiteste) {
    kasten(l, q, std::max(l.breite(s, false, 2), l.breite(breiteste, false, 2)) + 20, 34);
    mitte(l, s, {0, 0, q.b, q.h}, false, 2, hex(q.s.farbe), q.s.schatten);
}
void hudTasten(Leinwand& l, Modul& q) {
    kasten(l, q, 134, 160);
    struct T { const char* s; int vk; float x, y, b, h; };
    static const T tasten[]{{"W", 'W', 48, 8, 38, 36}, {"A", 'A', 8, 46, 38, 36}, {"S", 'S', 48, 46, 38, 36}, {"D", 'D', 88, 46, 38, 36},
                            {"LMB", VK_LBUTTON, 8, 84, 58, 36}, {"RMB", VK_RBUTTON, 68, 84, 58, 36}, {"", VK_SPACE, 8, 122, 118, 30}};
    const bool vorn = eingabe::vorn();
    for (auto& k : tasten) {
        const bool unten = vorn && (GetAsyncKeyState(k.vk) & 0x8000);
        const Rechteck r{k.x, k.y, k.b, k.h};
        l.flaeche(r, unten ? grau(1, .78f) : grau(0, .42f), {}, 0, std::min(8.f, static_cast<float>(q.s.ecken)));
        const Farbe f = unten ? hex(0x111111) : hex(q.s.farbe);
        if (*k.s) mitte(l, k.s, r, false, 2, f, q.s.schatten && !unten);
        else l.flaeche({k.x + 39, k.y + 13, 40, 4}, f);
    }
}
// Biom-Namen wie in Java. Bedrock benutzt innen teils noch alte Namen
std::string biomName(std::string s) {
    static const struct { const char *innen, *java; } anders[]{
        {"extreme_hills", "Windswept Hills"}, {"extreme_hills_mutated", "Windswept Gravelly Hills"}, {"extreme_hills_plus_trees", "Windswept Forest"},
        {"swampland", "Swamp"}, {"hell", "Nether Wastes"}, {"soulsand_valley", "Soul Sand Valley"}, {"ice_plains", "Snowy Plains"}, {"ice_plains_spikes", "Ice Spikes"},
        {"mushroom_island", "Mushroom Fields"}, {"stone_beach", "Stony Shore"}, {"cold_beach", "Snowy Beach"}, {"roofed_forest", "Dark Forest"}, {"cold_taiga", "Snowy Taiga"},
        {"mega_taiga", "Old Growth Pine Taiga"}, {"redwood_taiga_mutated", "Old Growth Spruce Taiga"}, {"birch_forest_mutated", "Old Growth Birch Forest"},
        {"savanna_mutated", "Windswept Savanna"}, {"jungle_edge", "Sparse Jungle"}, {"mesa", "Badlands"}, {"mesa_bryce", "Eroded Badlands"}, {"mesa_plateau_stone", "Wooded Badlands"}};
    if (const size_t p = s.find(':'); p != std::string::npos) s.erase(0, p + 1);
    for (auto& a : anders) if (s == a.innen) return a.java;
    bool gross = true;
    for (char& c : s) { if (c == '_') c = ' '; else if (gross && c >= 'a' && c <= 'z') c -= 32; gross = c == ' '; }
    return s;
}
void hudZeilen(Leinwand& l, Modul& q, std::vector<std::string>& z) {
    if (z.empty()) z.push_back(q.name);
    float breit = 0;
    for (auto& s : z) breit = std::max(breit, l.breite(s, false, 2));
    kasten(l, q, breit + 20, 16 + 18.f * static_cast<float>(z.size()));
    for (size_t i = 0; i < z.size(); ++i) l.text(z[i], 10, 24 + 18.f * static_cast<float>(i), false, 2, hex(q.s.farbe), q.s.schatten);
}
void hudOrt(Leinwand& l, Modul& q, bool bearbeiten) {
    spiel::Ort o;
    if (!spiel::ort(o)) {
        if (!bearbeiten) return;  // im Hauptmenü gibt es keinen Ort
        o = {0, 64, 0, 180, "plains"};
    }
    std::vector<std::string> z;
    char b[96];
    if (g_ortWerte.position) {
        if (g_ortWerte.komma) std::snprintf(b, sizeof b, "XYZ: %.2f / %.2f / %.2f", o.x, o.y, o.z);
        else std::snprintf(b, sizeof b, "XYZ: %d / %d / %d", static_cast<int>(std::floor(o.x)), static_cast<int>(std::floor(o.y + .01f)), static_cast<int>(std::floor(o.z)));
        z.push_back(b);
    }
    if (g_ortWerte.richtung) {
        static const char* kRichtung[]{"South (+Z)", "West (-X)", "North (-Z)", "East (+X)"};
        z.push_back(std::string("Facing: ") + kRichtung[static_cast<int>(std::floor(o.drehung / 90 + .5f)) & 3]);
    }
    if (g_ortWerte.biom && spiel::biomDa()) z.push_back("Biome: " + (o.biom.empty() ? "-" : biomName(o.biom)));
    hudZeilen(l, q, z);
}
void hudUhr(Leinwand& l, Modul& q) {
    std::vector<std::string> z;
    char b[48];
    if (g_uhr.zeit) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        const int h = g_uhr.lang ? t.wHour : (t.wHour + 11) % 12 + 1;
        int n = std::snprintf(b, sizeof b, g_uhr.lang ? "%02d:%02d" : "%d:%02d", h, t.wMinute);
        if (g_uhr.sekunden) n += std::snprintf(b + n, sizeof b - static_cast<size_t>(n), ":%02d", t.wSecond);
        if (!g_uhr.lang) std::snprintf(b + n, sizeof b - static_cast<size_t>(n), t.wHour < 12 ? " AM" : " PM");
        z.push_back(b);
    }
    if (g_uhr.spielzeit) {
        const ULONGLONG s = (GetTickCount64() - g_spielStart) / 1000;
        if (g_uhr.sekunden) std::snprintf(b, sizeof b, "Played: %llu:%02llu:%02llu", s / 3600, s / 60 % 60, s % 60);
        else std::snprintf(b, sizeof b, "Played: %lluh %02llum", s / 3600, s / 60 % 60);
        z.push_back(b);
    }
    hudZeilen(l, q, z);
}
// Kennung eines Items ohne „minecraft:“ und als lesbarer Name
std::string itemId(const std::string& s) { const size_t p = s.find(':'); return p == std::string::npos ? s : s.substr(p + 1); }
std::string itemName(const std::string& s) {
    std::string n = itemId(s);
    bool gross = true;
    for (char& z : n) { if (z == '_') z = ' '; else if (gross && z >= 'a' && z <= 'z') z -= 32; gross = z == ' '; }
    return n;
}
Farbe materialFarbe(const std::string& id) {
    static const struct { const char* wort; unsigned farbe; } kMaterial[]{{"netherite", 0x6B5F66}, {"diamond", 0x5DE5DC}, {"golden", 0xFCDD4C}, {"iron", 0xE0E0E0}, {"chainmail", 0x9A9A9A}, {"copper", 0xD9774F},
        {"leather", 0xA9683F}, {"turtle", 0x4FB05A}, {"stone", 0x9A9A9A}, {"wooden", 0xA07A48}, {"elytra", 0xB4A7D6}, {"trident", 0x5FA79A}, {"mace", 0x8F8F9B}};
    for (auto& k : kMaterial) if (id.find(k.wort) != std::string::npos) return hex(k.farbe);
    return kText;
}
// Echtes Bild eines Items an diese Stelle malen. Wartet = noch nicht geladen, Fehlt = gibt es nicht
itembilder::Stand itemBild(Leinwand& l, const std::string& name, const Rechteck& r, const Rechteck& teil = {0, 0, 32, 32}, Farbe f = kWeiss) {
    constexpr int kante = itembilder::kKante, ganz = 256, zahl = 64;
    struct Platz { std::string name; ULONGLONG zeit = 0; };
    static Platz platz[zahl];
    static std::vector<std::uint32_t> bild(static_cast<size_t>(ganz) * ganz), eins(static_cast<size_t>(kante) * kante);
    static unsigned nr = 1;
    int i = 0, alt = 0;
    while (i < zahl && platz[i].name != name) { if (platz[i].zeit < platz[alt].zeit) alt = i; ++i; }
    if (i == zahl) {
        const auto st = itembilder::holen(name, eins.data());
        if (st != itembilder::Stand::Da) return st;
        platz[i = alt].name = name; ++nr;  // am längsten nicht gebrauchter Platz
        for (int y = 0; y < kante; ++y) std::memcpy(&bild[static_cast<size_t>((i / 8 * kante + y) * ganz + i % 8 * kante)], &eins[static_cast<size_t>(y * kante)], static_cast<size_t>(kante) * 4);
    }
    platz[i].zeit = GetTickCount64();
    l.kacheln = bild.data(); l.kachelnNr = nr;
    l.kachel(r, i, teil, f);
    return itembilder::Stand::Da;
}
void hudRuestung(Leinwand& l, Modul& q, bool bearbeiten) {
    welt::Habe h;
    if (!welt::habe(h)) {
        if (!bearbeiten) return;
        h.ruestung[0] = {"minecraft:diamond_helmet", 1, 60, 363}; h.ruestung[1] = {"minecraft:diamond_chestplate", 1, 20, 528};
        h.ruestung[2] = {"minecraft:iron_leggings", 1, 190, 225}; h.ruestung[3] = {"minecraft:iron_boots", 1, 180, 195}; h.hand = {"minecraft:diamond_sword", 1, 100, 1561};
    }
    static const Bild* const kTeile[]{&atlas::helm, &atlas::brust, &atlas::beine, &atlas::schuhe};
    struct Zeile { const Bild* b; Farbe f; std::string t; float rest; bool balken; std::string item; };
    std::vector<Zeile> z;
    auto dazu = [&](const welt::Ding& d, const Bild* b) {
        if (!d.anzahl) return;
        Zeile n{b, materialFarbe(itemId(d.name)), "", 1, d.hoechstens > 0, d.name};
        if (d.hoechstens > 0) {
            const int uebrig = std::clamp(d.hoechstens - d.schaden, 0, d.hoechstens);
            n.rest = static_cast<float>(uebrig) / static_cast<float>(d.hoechstens);
            if (uebrig < d.hoechstens || !g_ruestung.vollWeg) n.t = g_ruestung.prozent ? std::to_string(static_cast<int>(std::floor(std::max(n.rest * 100, uebrig ? 1.f : 0.f)))) + "%" : std::to_string(uebrig) + (g_ruestung.hoechstens ? "/" + std::to_string(d.hoechstens) : "");
        } else if (d.anzahl > 1) n.t = "x" + std::to_string(d.anzahl);
        z.push_back(std::move(n));
    };
    for (int i = 0; i < 4; ++i) if (g_ruestung.teil[i]) dazu(h.ruestung[i], kTeile[i]);
    const std::string inHand = itemId(h.hand.name);
    auto art = [&](const char* ende) { return inHand.ends_with(ende); };
    if (g_ruestung.hand) dazu(h.hand, art("_sword") ? &atlas::schwert : art("_pickaxe") || art("_hoe") ? &atlas::hacke : art("_axe") ? &atlas::axt : art("_shovel") ? &atlas::schaufel : &atlas::block);
    if (z.empty()) { if (bearbeiten) hudText(l, q, "Armor", ""); return; }
    float breit = 0;
    for (auto& e : z) breit = std::max(breit, l.breite(e.t, false, 2));
    const bool feld = g_ruestung.feld, neben = g_ruestung.neben, seitlich = neben && g_ruestung.wo, links = neben ? g_ruestung.wo == 1 : g_ruestung.links;
    if (!neben && links && g_ruestung.vollWeg && g_ruestung.prozent) breit = std::max(breit, l.breite("99%", false, 2));  // sonst springen die Felder, sobald die erste Zahl kommt
    const float zahl = static_cast<float>(z.size()), kb = neben && !seitlich ? std::max(kFach, breit + 4) : kFach, oben = neben && !seitlich ? feld ? 24.f : 28.f : 0.f, pad = feld || seitlich ? 0.f : 4.f;
    const float spalte = !neben && links && breit > 0 ? breit + 18 : 0;  // Platz für die Zahlen links vom Untereinander
    auto weit = [&](const Zeile& e) { return kFach + (e.t.empty() ? 0.f : l.breite(e.t, false, 2) + 12); };
    float b = neben ? kb * zahl + 2 * pad : kFach + (breit > 0 ? breit + 18 : 0);
    if (seitlich) { b = 4 * (zahl - 1); for (auto& e : z) b += weit(e); }
    const float hoch = neben ? oben + kFach : kFach * zahl;
    if (feld) { q.b = b; q.h = hoch; } else kasten(l, q, b, hoch);
    if (feld && !seitlich) l.flaeche({spalte, oben, neben ? b : kFach, neben ? kFach : hoch}, kFachRahmen, kPlatteRand, 2, 5);
    float x = 0;
    for (size_t i = 0; i < z.size(); ++i) {
        const auto& e = z[i];
        const float tb = l.breite(e.t, false, 2);
        Rechteck r{neben ? pad + kb * static_cast<float>(i) : spalte, neben ? oben : kFach * static_cast<float>(i), kb, kFach};
        if (seitlich) { r.x = x + (links ? weit(e) - kFach : 0); x += weit(e) + 4; }
        if (feld) {
            if (seitlich) l.flaeche(r, kFachRahmen, kPlatteRand, 2, 5);
            const Rechteck in{r.x + 4, r.y + 4, r.b - 8, r.h - 8};
            l.flaeche(in, kFachInnen);
            l.flaeche({in.x, in.y, in.b, 2}, kTiefDunkel); l.flaeche({in.x, in.y, 2, in.h}, kTiefDunkel);
        }
        const float bx = std::round(r.x + (r.b - 32) / 2), by = r.y + (e.balken ? 5.f : 8.f);
        if (itemBild(l, e.item, {bx, by, 32, 32}) == itembilder::Stand::Fehlt) l.bild(*e.b, bx, by, 2, e.f);  // eigenes Zeichen nur, wenn Minecraft kein Bild hat
        const Farbe rest = e.rest > .5f ? kVoll : e.rest > .25f ? kHalb : e.rest > .1f ? kWenig : kLeer;
        if (e.balken) { l.flaeche({bx, r.y + 38, 32, 4}, grau(0, .9f)); l.flaeche({bx, r.y + 38, std::max(2.f, std::round(16 * e.rest) * 2), 2}, rest); }
        const Farbe f = g_ruestung.farbig && e.balken ? rest : hex(q.s.farbe);
        if (neben && !seitlich) mitte(l, e.t, {r.x, oben - 22, r.b, 20}, false, 2, f, q.s.schatten);
        else l.text(e.t, std::round(links ? r.x - 8 - tb : r.x + kFach + 8), r.y + 31, false, 2, f, q.s.schatten);
    }
}
void hudZaehler(Leinwand& l, Modul& q, bool bearbeiten) {
    welt::Habe h;
    const bool da = welt::habe(h);
    if (!da && !bearbeiten) return;
    if (!da) { h.hand = {"minecraft:cobblestone", 64, 0, 0}; h.inventar = {h.hand, h.hand, {"minecraft:arrow", 48, 0, 0}, {"minecraft:totem_of_undying", 1, 0, 0}}; }
    std::vector<std::string> z;
    auto zaehle = [&](auto&& passt) { int n = 0; for (auto& d : h.inventar) if (passt(itemId(d.name))) n += d.anzahl; return n; };
    const std::string hand = itemId(h.hand.name);
    if (g_zaehler.hand && h.hand.anzahl && h.hand.hoechstens <= 0) z.push_back(itemName(hand) + ": " + std::to_string(zaehle([&](const std::string& s) { return s == hand; })));
    for (int i = 0; i < kGezaehltZahl; ++i) {
        if (!g_zaehler.an[i]) continue;
        auto& k = kGezaehlt[i];
        const int n = zaehle([&](const std::string& s) { return std::any_of(k.items.begin(), k.items.end(), [&](const char* x) { return s == x; }); });
        if (n || g_zaehler.null) z.push_back(std::string(k.name) + ": " + std::to_string(n));
    }
    if (z.empty() && !bearbeiten) return;
    hudZeilen(l, q, z);
}
std::string stufeText(int stufe) {  // 0 = I
    static const char* const kRoemisch[]{"I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X"};
    return stufe >= 0 && stufe < 10 ? kRoemisch[stufe] : std::to_string(stufe + 1);
}
constexpr Farbe kDunkelRand = hex(0x101010);  // hebt Zahlen vom Symbol dahinter ab
// Eigene enge römische Zahlen mit dunklem Rand: in der Schrift ist jedes „I“ so breit wie ein „M“. rechts = rechte Kante
void roemisch(Leinwand& l, const std::string& t, float rechts, float oben, Farbe f) {
    struct Zeichen { char c; int breit; unsigned char reihe[7]; };
    static constexpr Zeichen kZ[]{{'I', 3, {7, 2, 2, 2, 2, 2, 7}}, {'V', 5, {17, 17, 17, 17, 10, 10, 4}}, {'X', 5, {17, 17, 10, 4, 10, 17, 17}}};
    auto z = [&](char c) { return std::find_if(std::begin(kZ), std::end(kZ), [&](const Zeichen& q) { return q.c == c; }); };
    int breit = -1;
    for (char c : t) { if (z(c) == std::end(kZ)) { l.text(t, rechts - l.breite(t, false, 2), oben + 14, false, 2, f); return; } breit += z(c)->breit + 1; }  // über X als normale Zahl
    for (int rand = 1; rand >= 0; --rand) {
        float x = rechts - 2 * static_cast<float>(breit);
        const float d = static_cast<float>(rand);
        for (char c : t) {
            const Zeichen& q = *z(c);
            for (int y = 0; y < 7; ++y) for (int s = 0; s < q.breit; ++s) if (q.reihe[y] >> (q.breit - 1 - s) & 1) l.flaeche({x + 2 * static_cast<float>(s) - d, oben + 2 * static_cast<float>(y) - d, 2 + 2 * d, 2 + 2 * d}, rand ? kDunkelRand : f);
            x += 2 * static_cast<float>(q.breit + 1);
        }
    }
}
// Je Effekt ein Feld mit Minecrafts Symbol, Stärke oben rechts, Zeit unten
void effektFelder(Leinwand& l, Modul& q, const std::vector<welt::Effekt>& e) {
    static const char* const kBilder[]{"", "speed", "slowness", "haste", "mining_fatigue", "strength", "", "", "jump_boost", "nausea", "regeneration", "resistance", "fire_resistance", "water_breathing", "invisibility", "blindness", "night_vision",
        "hunger", "weakness", "poison", "wither", "health_boost", "absorption", "", "levitation", "poison", "conduit_power", "slow_falling", "bad_omen", "village_hero", "darkness", "trial_omen", "wind_charged", "weaving", "oozing", "infested", "raid_omen",
        "breath_of_the_nautilus", "freezing"};
    constexpr float kLuecke = 4;
    q.b = kFach; q.h = (kFach + kLuecke) * static_cast<float>(e.size()) - kLuecke;
    static float da[64];  // neue Felder wachsen herein, je Nummer des Effekts
    for (int i = 0; i < 64; ++i) if (std::none_of(e.begin(), e.end(), [&](const welt::Effekt& w) { return w.id == i; })) da[i] = 0;
    const float deck = l.deck;
    for (size_t i = 0; i < e.size(); ++i) {
        float& t = da[e[i].id & 63];
        t = g_aus.bewegung ? std::min(1.f, t + g_dt / kZeit) : 1;
        l.deck = deck * weich(t);
        const Rechteck r{0, (kFach + kLuecke) * static_cast<float>(i), kFach, kFach};
        if (q.s.hintergrund) { l.flaeche(r, kFachRahmen, kPlatteRand, 2, 5); l.flaeche({r.x + 4, r.y + 4, r.b - 8, r.h - 8}, kFachInnen); }
        const std::string n = e[i].id > 0 && e[i].id < static_cast<int>(std::size(kBilder)) ? kBilder[e[i].id] : "";
        if (n.empty() || itemBild(l, "textures/ui/" + n + "_effect", {r.x + 6, r.y + 6, 36, 36}, {0, 0, 18, 18}) == itembilder::Stand::Fehlt) l.bild(q.klein, r.x + (kFach - static_cast<float>(q.klein.b)) / 2, r.y + (kFach - static_cast<float>(q.klein.h)) / 2, 1, kWeiss);
        const int s = e[i].dauer / 20, min = (s + 30) / 60;  // gerundet: 1:59 ist 2m, nicht 1m
        const std::string zeit = e[i].dauer < 0 ? "∞" : min >= 60 ? std::to_string((min + 30) / 60) + "h" : s >= 60 ? std::to_string(min) + "m" : std::to_string(s) + "s", stark = e[i].stufe > 0 ? stufeText(e[i].stufe) : "";
        const Farbe hell = hex(q.s.farbe);
        roemisch(l, stark, r.x + r.b - 6, r.y + 7, hell);
        const float g = e[i].dauer < 0 ? 3.f : 2.f, tx = std::round(r.x + (r.b - l.breite(zeit, false, g)) / 2), ty = r.y + r.h - (e[i].dauer < 0 ? 4 : 7);
        for (int k = 0; k < 9; ++k) if (k != 4) l.text(zeit, tx + static_cast<float>(k % 3 - 1), ty + static_cast<float>(k / 3 - 1), false, g, kDunkelRand, false);
        l.text(zeit, tx, ty, false, g, hell, false);
    }
    l.deck = deck;
}
void hudEffekte(Leinwand& l, Modul& q, bool bearbeiten) {
    std::vector<welt::Effekt> e;
    if (!welt::effekte(e) && !bearbeiten) return;
    if (e.empty()) { if (!bearbeiten) return; e = {{1, 1660, 1}, {16, 9600, 0}}; }
    static const char* const kNamen[]{"", "Speed", "Slowness", "Haste", "Mining Fatigue", "Strength", "Instant Health", "Instant Damage", "Jump Boost", "Nausea", "Regeneration", "Resistance", "Fire Resistance",
        "Water Breathing", "Invisibility", "Blindness", "Night Vision", "Hunger", "Weakness", "Poison", "Wither", "Health Boost", "Absorption", "Saturation", "Levitation", "Fatal Poison", "Conduit Power",
        "Slow Falling", "Bad Omen", "Village Hero", "Darkness", "Trial Omen", "Wind Charged", "Weaving", "Oozing", "Infested", "Raid Omen", "Breath of the Nautilus", "Freezing"};
    if (g_effektWerte.bilder) { effektFelder(l, q, e); return; }
    std::vector<std::string> z;
    for (auto& v : e) {
        std::string t = v.id < static_cast<int>(std::size(kNamen)) ? kNamen[v.id] : "Effect " + std::to_string(v.id);
        if (v.stufe) t += " " + stufeText(v.stufe);
        if (v.dauer < 0) t += " ∞";
        else {
            const int s = v.dauer / 20;
            char b[24];
            if (s >= 3600) std::snprintf(b, sizeof b, " %d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
            else std::snprintf(b, sizeof b, " %d:%02d", s / 60, s % 60);
            t += b;
        }
        z.push_back(std::move(t));
    }
    hudZeilen(l, q, z);
}

// ---------- Minimap ----------
// Unter Dächern und in der Erde zeigt die Karte mehr, als man sieht. Auf fremden Servern entscheidet deshalb der Besitzer
struct Erlaubnis { bool name, eigen, realm, frei; };
Erlaubnis erlaubnis(const welt::Blick& b, const char* wort);
bool ebeneErlaubt(const welt::Blick& b) {
    static std::string welt = "\n";
    static ULONGLONG zeit = 0, seit = 0;
    static bool frei = false, gesagt = false;
    const ULONGLONG jetzt = GetTickCount64();
    const bool neu = welt != b.welt;
    if (neu) { welt = b.welt; seit = jetzt; gesagt = false; }
    if (neu || jetzt - zeit > (frei ? 10000u : 2000u)) { zeit = jetzt; frei = erlaubnis(b, "[minimap]").frei; }
    if (!frei && !gesagt && jetzt - seit > 5000) { gesagt = true; melde("Map shows the surface", "Height needs [basalt] in name", &atlas::globus_klein); }
    return frei;
}
void hudKarte(Leinwand& l, Modul& q, bool bearbeiten) {
    welt::Blick b;
    const bool da = welt::blick(b);
    if (!da && !bearbeiten) return;
    if (da) wegeWelt(b);
    const bool ebene = da && g_karte.ebene && ebeneErlaubt(b);
    if (ebene && g_szene != Szene::Karte) welt::ebene(g_karte.versatz);  // die Weltkarte fragt selbst nach einer Höhe
    q.b = kKartenKante; q.h = kKartenKante + (g_karte.ort ? 26 : 0);
    const Rechteck r{0, 0, kKartenKante, kKartenKante};
    const float ecken = g_karte.rund ? kKartenKante / 2 : static_cast<float>(q.s.ecken), mitteK = kKartenKante / 2;
    // Das Bild reicht weiter als der Ausschnitt, deshalb wird es nur ab und zu neu gemacht
    static std::vector<std::uint32_t> bild;
    static int mx = 0, mz = 0;
    static unsigned nr = 0;
    static ULONGLONG zeit = 0;
    static bool gibt = false;
    const ULONGLONG jetzt = GetTickCount64();
    if (da && (jetzt - zeit > 250 || std::abs(b.x - static_cast<float>(mx)) > 12 || std::abs(b.z - static_cast<float>(mz)) > 12)) {
        bild.resize(static_cast<size_t>(welt::kKarte) * welt::kKarte);
        zeit = jetzt; mx = static_cast<int>(std::floor(b.x)); mz = static_cast<int>(std::floor(b.z));
        gibt = welt::karte(mx, mz, bild.data());
        if (gibt) ++nr;
    }
    // Norden ist oben: Drehung 180 zeigt nach oben. Dreht die Karte mit, bleibt der Pfeil stehen
    const float winkel = (b.drehung - 180) * .0174533f, dreh = g_karte.drehen ? winkel : 0, radius = static_cast<float>(g_karte.bloecke);
    if (da && gibt) {
        l.karte = bild.data(); l.karteNr = nr;
        const float g = static_cast<float>(welt::kKarte);
        l.kartenbild(r, (b.x - static_cast<float>(mx)) / g + .5f, (b.z - static_cast<float>(mz)) / g + .5f, radius / g, dreh, kKarteLeer, kPlatteRand, 3, ecken);
    } else {
        l.flaeche(r, kKarteLeer, kPlatteRand, 3, ecken);
        mitte(l, !da ? "Minimap" : b.dimension == 1 && !ebene ? "No map here" : "Loading...", {0, 40, kKartenKante, 20}, false, 2, kNeben);
    }
    const float c = std::cos(dreh), s = std::sin(dreh), pro = mitteK / radius, rand = mitteK - 9;
    auto setze = [&](float dx, float dz, bool klemmen, auto&& male) {
        float px = (c * dx + s * dz) * pro, py = (c * dz - s * dx) * pro;
        const float weit = g_karte.rund ? std::hypot(px, py) : std::max(std::abs(px), std::abs(py));
        if (weit > rand) { if (!klemmen) return; px *= rand / weit; py *= rand / weit; }
        male(std::round(mitteK + px), std::round(mitteK + py));
    };
    setze(0, -1e5f, true, [&](float x, float y) { mitte(l, "N", {x - 6, y - 6, 12, 12}, true, 1, kWeiss); });
    if (da && g_karte.punkte && zustand(g_module[kWege]) == Zustand::An) for (auto& p : g_punkte) if (p.an && p.dimension == b.dimension)
        setze(static_cast<float>(p.x) + .5f - b.x, static_cast<float>(p.z) + .5f - b.z, true, [&](float x, float y) { l.flaeche({x - 5, y - 5, 10, 10}, hex(p.farbe), grau(0, .9f), 2); });
    l.pfeil({mitteK - 8, mitteK - 8, 16, 16}, winkel - dreh, kWeiss, grau(0, .9f));
    if (ebene && g_karte.versatz) {
        char h[32];
        std::snprintf(h, sizeof h, "Y %d (%+d)", welt::ebeneHoehe(), g_karte.versatz);
        const Rechteck u{std::round(mitteK - l.breite(h, true, 1) / 2 - 5), kKartenKante - 30, l.breite(h, true, 1) + 10, 17};
        l.flaeche(u, grau(0, .6f));
        mitte(l, h, u, true, 1, kWeiss);
    }
    if (!g_karte.ort) return;
    char t[48];
    std::snprintf(t, sizeof t, "%d %d %d", static_cast<int>(std::floor(b.x)), static_cast<int>(std::floor(b.y - 1.61f)), static_cast<int>(std::floor(b.z)));
    mitte(l, t, {0, kKartenKante + 4, kKartenKante, 20}, false, l.breite(t, false, 2) > kKartenKante ? 1.f : 2.f, hex(q.s.farbe), q.s.schatten);
}
// ---------- Punkte der Welt auf dem Bildschirm ----------
struct Kamera {
    float ort[3], rechts[3], hoch[3], vor[3], mal, mx, my;
    Kamera(const welt::Blick& b, float B, float H) : mal(H / 2 / std::tan(b.sichtfeld / 2)), mx(B / 2), my(H / 2) {
        const float t = b.drehung * .0174533f, n = b.neigung * .0174533f, st = std::sin(t), ct = std::cos(t), sn = std::sin(n), cn = std::cos(n);
        const float a[3][3]{{-ct, 0, -st}, {-st * sn, cn, ct * sn}, {-st * cn, -sn, ct * cn}};
        std::memcpy(ort, b.kamera, sizeof ort); std::memcpy(rechts, a[0], sizeof rechts); std::memcpy(hoch, a[1], sizeof hoch); std::memcpy(vor, a[2], sizeof vor);
    }
    struct P { float x, y, tief; };
    P sicht(float x, float y, float z) const {  // rechts, hoch, Tiefe in Blöcken
        const float d[3]{x - ort[0], y - ort[1], z - ort[2]};
        auto mit = [&](const float (&a)[3]) { return a[0] * d[0] + a[1] * d[1] + a[2] * d[2]; };
        return {mit(rechts), mit(hoch), mit(vor)};
    }
    P bild(const P& p) const { return {mx + p.x / p.tief * mal, my - p.y / p.tief * mal, p.tief}; }
};
// Beim Umsehen und beim Blick von vorn zeigt die Kamera woanders hin als der Spieler, dann säßen Markierungen falsch
std::string ohneFarben(const std::string& s) {  // §x
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) if (static_cast<unsigned char>(s[i]) == 0xC2 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0xA7) i += 2; else r += s[i];
    return r;
}
bool blickPasst() { return !spiel::freelookLaeuft() && spiel::ansicht() != 2; }
// ---------- Waypoints in der Welt ----------
void wegeMalen(Leinwand& l, float B, float H) {
    welt::Blick b;
    if (!blickPasst() || !welt::blick(b)) return;
    wegeWelt(b);
    const Kamera kam(b, B, H);
    const float g = static_cast<float>(g_wege.groesse) / 100;
    struct Ziel { const Punkt* p; float x, y, weit; };
    std::vector<Ziel> ziele;
    for (auto& p : g_punkte) {
        if (!p.an || p.dimension != b.dimension) continue;
        const float d[3]{static_cast<float>(p.x) + .5f - b.x, static_cast<float>(p.y) + 1.f - b.y, static_cast<float>(p.z) + .5f - b.z};
        const float weit = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        const auto s = kam.sicht(static_cast<float>(p.x) + .5f, static_cast<float>(p.y) + 1.f, static_cast<float>(p.z) + .5f);
        if (s.tief < .1f || (g_wege.weit && weit > static_cast<float>(g_wege.weit))) continue;
        const auto [x, y, tief] = kam.bild(s);
        if (x > -100 && y > -100 && x < B + 100 && y < H + 100) ziele.push_back({&p, x, y, weit});
    }
    std::sort(ziele.begin(), ziele.end(), [](const Ziel& a, const Ziel& c) { return a.weit > c.weit; });  // nahe zuletzt, also oben
    for (auto& z : ziele) {
        const float k = std::round(26 * g);
        const Rechteck r{std::round(z.x - k / 2), std::round(z.y - k / 2), k, k};
        l.flaeche(r, hex(z.p->farbe, .85f), grau(0, .8f), 2);
        size_t ende = 1;
        while (ende < z.p->name.size() && (z.p->name[ende] & 0xC0) == 0x80) ++ende;
        const unsigned f = z.p->farbe, hell = ((f >> 16 & 255) * 3 + (f >> 8 & 255) * 6 + (f & 255)) / 10;
        mitte(l, z.p->name.substr(0, ende), r, false, 2 * g, hell > 150 ? hex(0x111111) : kWeiss, false);
        std::string s = g_wege.name ? z.p->name : "";
        if (g_wege.entfernung) s += (s.empty() ? "" : " ") + (z.weit < 1000 ? std::to_string(std::lround(z.weit)) + "m" : std::to_string(std::lround(z.weit / 100) / 10) + "." + std::to_string(std::lround(z.weit / 100) % 10) + "km");
        if (s.empty()) continue;
        const float mb = l.breite(s, false, 2 * g) + 12, mh = 22 * g;
        const Rechteck u{std::round(z.x - mb / 2), r.y + r.h + 3, mb, mh};
        l.flaeche(u, grau(0, .45f));
        mitte(l, s, u, false, 2 * g, kWeiss);
    }
}

// ---------- Rahmen um den Block, auf den man zeigt ----------
// Gezeichnet wird er von Minecraft selbst in der Welt (weltrahmen.cpp), hier kommen nur die Werte her
void umrissMalen(Leinwand&, float, float H) {
    welt::erwarte(welt::Ziel); welt::erwarte(welt::Sicht);  // Lesefehler: Teil aus, Minecraft zeichnet wieder
    const Farbe f = hex(g_umriss.farbe, static_cast<float>(g_umriss.deckkraft) / 100);
    if (!g_flugAn) spiel::rahmenAn();
    weltrahmen::setze({!g_flugAn, g_umriss.regenbogen, static_cast<float>(g_umriss.dick), H, g_umriss.tempo, {f.r, f.g, f.b, f.a}});
}

// ---------- Gerade Strecken in der Welt ----------
void strecke(Leinwand& l, const Kamera& kam, const float (&p)[3], const float (&q)[3], float dick, Farbe f) {
    constexpr float kNah = .05f;
    auto s = kam.sicht(p[0], p[1], p[2]), t = kam.sicht(q[0], q[1], q[2]);
    if (s.tief < kNah && t.tief < kNah) return;
    if (s.tief < kNah || t.tief < kNah) {  // am Bildschirm abschneiden
        auto& weg = s.tief < kNah ? s : t;
        const auto& da = s.tief < kNah ? t : s;
        const float m2 = (kNah - weg.tief) / (da.tief - weg.tief);
        weg = {weg.x + (da.x - weg.x) * m2, weg.y + (da.y - weg.y) * m2, kNah};
    }
    const auto a = kam.bild(s), b = kam.bild(t);
    // Auch am Rand des Bildes abschneiden: Linien dicht an der Kamera wären sonst riesig lang
    float von = 0, bis = 1;
    const float dx = b.x - a.x, dy = b.y - a.y, luft = dick + 4;
    auto kante = [&](float start, float weg, float min, float max) {
        if (std::abs(weg) < 1e-4f) return start >= min && start <= max;
        const float u = (min - start) / weg, v = (max - start) / weg;
        von = std::max(von, std::min(u, v)); bis = std::min(bis, std::max(u, v));
        return von < bis;
    };
    if (!kante(a.x, dx, -luft, kam.mx * 2 + luft) || !kante(a.y, dy, -luft, kam.my * 2 + luft)) return;
    l.linie(a.x + dx * von, a.y + dy * von, a.x + dx * bis, a.y + dy * bis, dick, f);
}
// ---------- Chunk Borders ----------
void chunksMalen(Leinwand& l, float B, float H) {
    welt::Blick b;
    if (!blickPasst() || !welt::blick(b)) return;
    const Kamera kam(b, B, H);
    const float fuss = b.y - 1.62f, x0 = std::floor(b.x / 16) * 16, z0 = std::floor(b.z / 16) * 16, dick = static_cast<float>(g_chunks.dick);
    const float oben = b.oben > b.unten ? static_cast<float>(b.oben) : 320.f, ganzUnten = b.oben > b.unten ? static_cast<float>(b.unten) : -64.f;
    const float unten = std::min(oben, g_chunks.unten ? ganzUnten : std::max(ganzUnten, std::floor(fuss + .01f)));  // unter dem Boden sieht man sonst ein Gewirr
    const Farbe f = hex(g_chunks.farbe), ecke = hex(kChunkEcke), nachbar = hex(kChunkNachbar, .7f);
    auto hoch = [&](float x, float z, float von, float bis, float d, Farbe w) { strecke(l, kam, {x, von, z}, {x, bis, z}, d, w); };
    if (g_chunks.nachbarn) for (int i = -1; i <= 2; ++i) for (int j = -1; j <= 2; ++j)
        if (i < 0 || i > 1 || j < 0 || j > 1) hoch(x0 + static_cast<float>(i) * 16, z0 + static_cast<float>(j) * 16, unten, oben, dick, nachbar);
    auto ring = [&](float y, float d, Farbe w) {
        strecke(l, kam, {x0, y, z0}, {x0 + 16, y, z0}, d, w); strecke(l, kam, {x0, y, z0 + 16}, {x0 + 16, y, z0 + 16}, d, w);
        strecke(l, kam, {x0, y, z0}, {x0, y, z0 + 16}, d, w); strecke(l, kam, {x0 + 16, y, z0}, {x0 + 16, y, z0 + 16}, d, w);
    };
    if (g_chunks.gitter) {  // alle 2 Blöcke, in der Höhe nur um den Spieler herum
        const float von = std::max(unten, std::floor((fuss - 24) / 2) * 2), bis = std::min(oben, von + 48);
        const Farbe fein = hex(g_chunks.farbe, .55f);
        for (int i = 2; i < 16; i += 2) {
            const float v = static_cast<float>(i);
            hoch(x0 + v, z0, von, bis, std::max(1.f, dick / 2), fein); hoch(x0 + v, z0 + 16, von, bis, std::max(1.f, dick / 2), fein);
            hoch(x0, z0 + v, von, bis, std::max(1.f, dick / 2), fein); hoch(x0 + 16, z0 + v, von, bis, std::max(1.f, dick / 2), fein);
        }
        for (float y = std::ceil(von / 2) * 2; y <= bis; y += 2) if (std::fmod(y, 16.f) != 0) ring(y, std::max(1.f, dick / 2), fein);
    }
    for (float y = std::ceil(unten / 16) * 16; y <= oben; y += 16) ring(y, dick, f);  // Minecraft teilt jeden Chunk auch in der Höhe alle 16 Blöcke
    ring(unten, dick, f);
    for (int i = 0; i < 4; ++i) hoch(x0 + static_cast<float>(i & 1) * 16, z0 + static_cast<float>(i >> 1) * 16, unten, oben, dick + 1, ecke);
}
// ---------- Hitboxes ----------
// [basalt] im Namen der Welt erlaubt alles auf einmal, wort nur die eine Funktion
constexpr char kVerbot[] = "[nobasalt]";
Erlaubnis erlaubnis(const welt::Blick& b, const char* wort) {
    std::string n = b.welt;
    for (char& c : n) if (c >= 'A' && c <= 'Z') c += 32;
    Erlaubnis e{n.find(wort) != std::string::npos || (n.find("[basalt]") != std::string::npos && std::strcmp(wort, kVerbot)), packs::eigeneWelt(), b.realm == 1, false};
    e.frei = e.name || e.eigen || e.realm;
    return e;
}
// Hitboxes und Health gehen überall: hinter Blöcken und von Unsichtbaren zeigen sie nichts. Ein Server kann sie mit [nobasalt] im Weltnamen verbieten
struct Erlaubt { const char* name; const Bild& bild; std::string welt = "\n"; ULONGLONG zeit = 0, seit = 0; bool frei = false, gesagt = false; };
bool darf(Erlaubt& r, const welt::Blick& b) {
    auto& [name, bild, welt, zeit, seit, frei, gesagt] = r;
    const ULONGLONG jetzt = GetTickCount64();
    const bool neu = welt != b.welt;
    if (neu) { welt = b.welt; seit = jetzt; gesagt = false; }
    if (neu || jetzt - zeit > (frei ? 10000u : 2000u)) {
        zeit = jetzt;
        const bool vorher = frei;
        const auto e = erlaubnis(b, kVerbot);
        frei = !e.name || e.eigen || e.realm;
        if (neu || frei != vorher) dateien::log(dateien::datenOrdner(), std::string(name) + (frei ? " erlaubt" : " gesperrt") + ": Welt \"" + b.welt + "\", [nobasalt] im Namen " + (e.name ? "ja" : "nein") + ", eigene Welt " + (e.eigen ? "ja" : "nein") + ", Realm " + (e.realm ? "ja" : "nein"));
    }
    if (!frei && !gesagt && jetzt - seit > 4000) { gesagt = true; melde(std::string(name) + " off", "This server does not allow it", &bild); }
    return frei;
}
Erlaubt g_infoFrei{"Info Box", atlas::info_klein}, g_kaestenFrei{"Hitboxes", atlas::kasten_klein}, g_lebenFrei{"Health", atlas::herz_klein}, g_kreuzFrei{"Hit Color", atlas::kreuz_klein};
// ---------- Locked Trades ----------
// Dieselbe Regel wie oben, der Name der Welt braucht [trades]. Anderswo gilt Minecrafts Sperre
void tausch() {
    static std::string welt = "\n";
    static ULONGLONG zeit = 0;
    static bool frei = false;
    welt::Blick b;
    if (!g_aus.handel || !welt::blick(b)) { spiel::handelFrei(false); return; }
    const ULONGLONG jetzt = GetTickCount64();
    const bool neu = welt != b.welt;
    if (neu || jetzt - zeit > 2000) {
        zeit = jetzt; welt = b.welt;
        const auto e = erlaubnis(b, "[trades]");
        if (neu || e.frei != frei) dateien::log(dateien::datenOrdner(), std::string("Locked Trades ") + (e.frei ? "erlaubt" : "gesperrt") + ": Welt \"" + b.welt + "\", eigene Welt " + (e.eigen ? "ja" : "nein") + ", Realm " + (e.realm ? "ja" : "nein"));
        frei = e.frei;
    }
    spiel::handelFrei(frei);
}
// Durch Blöcke sähe man fremde Spieler hinter Wänden: nur in eigenen Welten, Realms oder mit [basalt] im Weltnamen
bool kaestenDurch(const welt::Blick& b) {
    static std::string welt = "\n";
    static ULONGLONG zeit = 0, seit = 0;
    static bool frei = false, gesagt = false;
    if (!g_kaesten.durch) { welt = "\n"; return false; }
    const ULONGLONG jetzt = GetTickCount64();
    const bool neu = welt != b.welt;
    if (neu) { welt = b.welt; seit = jetzt; gesagt = false; }
    if (neu || jetzt - zeit > (frei ? 10000u : 2000u)) {
        zeit = jetzt;
        const auto e = erlaubnis(b, "[basalt]");
        const bool vorher = frei;
        frei = e.frei && !erlaubnis(b, kVerbot).name;
        if (neu || frei != vorher) dateien::log(dateien::datenOrdner(), std::string("Hitboxes durch Blöcke ") + (frei ? "erlaubt" : "gesperrt") + ": Welt \"" + b.welt + "\", eigene Welt " + (e.eigen ? "ja" : "nein") + ", Realm " + (e.realm ? "ja" : "nein"));
    }
    if (!frei && !gesagt && jetzt - seit > 4000) { gesagt = true; melde("Hitboxes hidden behind blocks", "Through Blocks needs [basalt] in name", &atlas::kasten_klein); }
    return frei;
}
// Kasten, Augenhöhe und Blickrichtung eines Wesens
void kastenLinien(const welt::Kasten& q, const KastenWerte& w, const float (&kamera)[3], bool durch, std::vector<weltrahmen::Linie>& aus) {
    const auto& gr = w.gruppe[KastenWerte::nr(q)];
    const float dick = static_cast<float>(gr.dick);
    auto farbe = [](unsigned c) { const Farbe f = hex(c); return weltrahmen::Farbe{f.r, f.g, f.b, 1}; };
    // Vor allem anderen gezeichnet verdeckt nichts mehr: dann die Kanten weglassen, die der Kasten selbst verdeckt
    auto ring = [&](const float (&e)[6], weltrahmen::Farbe f) {
        for (int a = 0; a < 3; ++a) for (int i = 0; i < 4; ++i) {
            const int u = (a + 1) % 3, v = (a + 2) % 3, su = i & 1, sv = i >> 1;
            if (e[a + 3] - e[a] < 1e-4f || (e[u + 3] - e[u] < 1e-4f && su) || (e[v + 3] - e[v] < 1e-4f && sv)) continue;
            if (durch && e[4] - e[1] > 1e-4f && !(su ? kamera[u] > e[u + 3] : kamera[u] < e[u]) && !(sv ? kamera[v] > e[v + 3] : kamera[v] < e[v])) continue;
            weltrahmen::Linie z{{}, {}, f, dick, durch};
            z.p[a] = e[a]; z.q[a] = e[a + 3]; z.p[u] = z.q[u] = e[u + 3 * su]; z.p[v] = z.q[v] = e[v + 3 * sv];
            aus.push_back(z);
        }
    };
    ring(q.ecken, farbe(q.trifft ? w.treffer : gr.farbe));
    if (!q.lebt) return;
    const float y = q.ecken[1] + (q.ecken[4] - q.ecken[1]) * (q.mensch ? .9f : .85f);  // so hoch sitzen die Augen etwa
    if (gr.augen) ring({q.ecken[0], y, q.ecken[2], q.ecken[3], y, q.ecken[5]}, farbe(0xFF0000));
    if (!gr.blick || !q.mitBlick) return;
    const float g = q.gier * .0174533f, n = q.neigung * .0174533f, x = (q.ecken[0] + q.ecken[3]) / 2, z = (q.ecken[2] + q.ecken[5]) / 2;
    aus.push_back({{x, y, z}, {x - std::sin(g) * std::cos(n) * 2, y - std::sin(n) * 2, z + std::cos(g) * std::cos(n) * 2}, farbe(0x0000FF), dick, durch});
}
// Gezeichnet wird in der Welt (weltrahmen.cpp), so verdeckt ein Körper die Linien hinter sich
void kaestenMalen(Leinwand&, float, float H) {
    welt::erwarte(welt::Wesen); welt::erwarte(welt::Sicht);  // Lesefehler: Teil aus
    welt::Blick b;
    if (!welt::blick(b) || !darf(g_kaestenFrei, b)) { weltrahmen::setzeLinien({}, H); return; }
    spiel::rahmenAn();
    weltrahmen::setzeLinien([w = g_kaesten, durch = kaestenDurch(b), flug = g_flugAn](std::vector<weltrahmen::Linie>& aus) {
        welt::Blick hier;
        std::vector<welt::Kasten> k;
        if (!welt::blick(hier) || !welt::kaesten(k, durch)) return;
        const bool aussen = flug || spiel::ansicht() > 0 || spiel::freelookLaeuft();
        // Gelesen wird für Hitboxes, Own Name und Health Indicator zusammen, jedes zeigt nur seinen Teil
        std::erase_if(k, [&](const welt::Kasten& q) { return !w.gruppe[KastenWerte::nr(q)].an || (q.eigen ? !aussen : q.weit > static_cast<float>(w.weite)); });
        for (bool zuletzt : {false, true}) for (auto& q : k) if (q.trifft == zuletzt) kastenLinien(q, w, hier.kamera, durch, aus);  // das getroffene obenauf
    }, H);
}
// ---------- Own Name und Health Indicator ----------
// Von vorn (F5) schaut die Kamera genau entgegengesetzt. Aus der eigenen Sicht gibt es nichts zu zeigen
bool vonAussen(welt::Blick& b) {
    if (g_flugAn || !welt::blick(b)) return false;
    if (spiel::freelookLaeuft()) {  // die Kamera kreist um den eigenen Kopf und schaut immer dorthin
        const float d[3]{b.x - b.kamera[0], b.y - b.kamera[1], b.z - b.kamera[2]}, weit = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (weit < .5f) return false;
        b.drehung = std::atan2(-d[0], d[2]) / .0174533f;
        b.neigung = -std::asin(std::clamp(d[1] / weit, -1.f, 1.f)) / .0174533f;
    } else if (spiel::ansicht() == 2) { b.drehung += 180; b.neigung = -b.neigung; }
    return true;
}
// Punkt über dem Kopf, dazu die Größe der Schrift: in der Nähe größer, aber immer lesbar
bool ueberKopf(const Kamera& kam, const welt::Kasten& k, float hoeher, float& x, float& y, float& g) {
    const auto s = kam.sicht((k.ecken[0] + k.ecken[3]) / 2, k.ecken[4] + hoeher, (k.ecken[2] + k.ecken[5]) / 2);
    if (s.tief < .3f) return false;
    const auto p = kam.bild(s);
    x = p.x; y = p.y;
    g *= std::clamp(8 / s.tief, .6f, 1.6f);
    return true;
}
void eigenerName(Leinwand& l, float B, float H) {
    welt::Blick b;
    std::vector<welt::Kasten> k;
    std::vector<welt::Mitspieler> n;
    welt::erwarte(welt::Rolle);
    const bool flug = g_flugAn && g_flug.selbst, frei = spiel::freelookLaeuft();  // beide nur aus der eigenen Sicht
    if (!flug && !frei && (!spiel::ansicht() || (spiel::ansicht() == 1 && !g_namen.hinten))) return;
    if (!(flug ? welt::blick(b) : vonAussen(b)) || !welt::kaesten(k) || !welt::spieler(n)) return;
    const auto wer = std::find_if(k.begin(), k.end(), [](const auto& q) { return q.eigen; });
    const auto name = std::find_if(n.begin(), n.end(), [](const auto& q) { return q.selbst; });
    if (wer == k.end() || name == n.end() || !wer->nameFrei) return;  // hinter Blöcken versteckt wie die Namen der anderen
    const Kamera kam(b, B, H);
    const auto s = kam.sicht((wer->ecken[0] + wer->ecken[3]) / 2, wer->ecken[4] + .5f, (wer->ecken[2] + wer->ecken[5]) / 2);
    if (s.tief < .3f) return;
    const auto [x, y, tief] = kam.bild(s);
    if (x < -B || y < -H || x > 2 * B || y > 2 * H) return;
    // Wie bei Minecraft: ein Punkt der Schrift ist immer 1/37,5 Block groß, der Name wird also mit der Figur kleiner.
    // Nur die Kanten liegen auf ganzen Pixeln, sonst wird die Schrift unscharf
    const float fein = l.faktor, p = kam.mal / tief / 37.5f * static_cast<float>(g_namen.groesse) / 100;
    if (p * fein < .3f) return;
    auto ganz = [&](float v, float ab) { return (std::round(v * fein + ab) - ab) / fein; };
    auto flaeche = [&](const Rechteck& q, Farbe f) {
        const float x0 = ganz(q.x, l.ox), y0 = ganz(q.y, l.oy);
        l.flaeche({x0, y0, std::max(1 / fein, ganz(q.x + q.b, l.ox) - x0), std::max(1 / fein, ganz(q.y + q.h, l.oy) - y0)}, f);
    };
    const std::string t = ohneFarben(name->name);
    static spielschrift::Schrift schrift;
    const auto zeichen = schrift.holen(t);
    float tb = 0;
    for (auto* z : zeichen) tb += static_cast<float>(z->weiter) * p;
    tb = zeichen.empty() ? l.breite(t, false, p) : tb - p;  // hinter dem letzten Zeichen steht kein Abstand
    const float rand = g_namen.art ? 3 * p : 2 * p, mb = tb + 2 * rand, mh = (g_namen.art ? 13 : 10) * p;
    const Rechteck r{x - mb / 2, y - mh / 2, mb, mh};
    const Farbe f = hex(g_namen.farbe);
    const float hell = f.r * .3f + f.g * .6f + f.b * .1f;
    if (g_namen.art == 2) {  // Schild wie ein Rang: volle Farbe, heller Streifen oben, dunkler unten
        flaeche({r.x - p, r.y - p, r.b + 2 * p, r.h + 2 * p}, grau(0, .8f));
        flaeche(r, f);
        flaeche({r.x, r.y, r.b, p}, grau(1, .4f));
        flaeche({r.x, r.y + r.h - p, r.b, p}, grau(0, .35f));
    } else {
        flaeche(r, grau(0, g_namen.art ? .55f : .35f));
        if (g_namen.art) for (const Rechteck& q : {Rechteck{r.x, r.y, r.b, p}, {r.x, r.y + r.h - p, r.b, p}, {r.x, r.y + p, p, r.h - 2 * p}, {r.x + r.b - p, r.y + p, p, r.h - 2 * p}}) flaeche(q, f);
    }
    const Farbe tinte = g_namen.art != 2 ? f : hell > .6f ? hex(0x1E1E1F) : kWeiss;
    const float unten = r.y + (g_namen.art ? 9.f : 8.f) * p;
    float tx = r.x + rand;
    if (zeichen.empty()) l.text(t, tx, unten, false, p, tinte, false);  // Minecrafts Schrift nicht gefunden: unsere
    for (auto* z : zeichen) {
        for (int zy = 0; zy < z->h; ++zy) for (int a = 0; a < z->b; ++a) {
            int e = a;
            while (e < z->b && z->p[static_cast<size_t>(zy * z->b + e)]) ++e;
            if (e > a) flaeche({tx + static_cast<float>(z->links + a) * p, unten + static_cast<float>(zy - z->oben) * p, static_cast<float>(e - a) * p, p}, tinte);
            a = e;
        }
        tx += static_cast<float>(z->weiter) * p;
    }
}
void lebenMalen(Leinwand& l, float B, float H) {
    welt::Blick b;
    std::vector<welt::Kasten> k;
    welt::erwarte(welt::Leben);
    if (!vonAussen(b) || !darf(g_lebenFrei, b) || !welt::kaesten(k)) return;
    const Kamera kam(b, B, H);
    std::sort(k.begin(), k.end(), [](const auto& a, const auto& c) { return a.weit > c.weit; });
    for (auto& q : k) {
        if (q.leben < 0 || (q.eigen ? !g_leben.selbst || !spiel::ansicht() : q.weit > static_cast<float>(g_leben.weite) || !(q.mensch ? g_leben.spieler : g_leben.mobs))) continue;
        float x, y, g = static_cast<float>(g_leben.groesse) / 100;
        if (!ueberKopf(kam, q, q.mensch ? .85f : .4f, x, y, g) || x < -100 || y < -100 || x > B + 100 || y > H + 100) continue;  // bei Spielern über dem Namen
        const float teil = q.hoechstens > 0 ? std::clamp(q.leben / q.hoechstens, 0.f, 1.f) : 1;
        const Farbe f = hex(!g_leben.nachLeben ? g_leben.farbe : q.hoechstens <= 0 ? 0xFFFFFF : teil > .6f ? g_leben.voll : teil > .3f ? g_leben.halb : g_leben.leer);
        const bool balken = g_leben.art != 1 && q.hoechstens > 0, zahl = g_leben.art != 2 || !balken;
        const std::string t = std::to_string(static_cast<int>(std::ceil(q.leben))) + (q.hoechstens > 0 ? " / " + std::to_string(static_cast<int>(std::ceil(q.hoechstens))) : "");
        const float bb = std::round(70 * g), tb = zahl ? l.breite(t, false, 2 * g) : 0, mb = std::max(balken ? bb : 0, tb) + 10 * g, th = zahl ? 20 * g : 4 * g, mh = th + (balken ? 9 * g : 0);
        const Rechteck r{std::round(x - mb / 2), std::round(y - mh), mb, mh};
        l.flaeche(r, grau(0, .4f));
        if (zahl) mitte(l, t, {r.x, r.y, r.b, th + 2 * g}, false, 2 * g, f);
        if (balken) { const Rechteck z{std::round(x - bb / 2), std::round(r.y + th), bb, std::round(5 * g)}; l.flaeche(z, grau(0, .7f)); l.flaeche({z.x, z.y, std::round(z.b * teil), z.h}, f); }
    }
}
// ---------- Info-Feld: was man gerade ansieht ----------
// Passendes Werkzeug je Block, nach Wörtern im Namen, der erste Treffer gilt. stufe: 0 egal, 1 Stein, 2 Eisen, 3 Diamant. noetig = sonst fällt nichts heraus
struct Werkzeug { const char* art; int stufe; bool noetig; };
bool werkzeugFuer(const std::string& n, Werkzeug& w) {
    auto hat = [&](std::initializer_list<const char*> l) { return std::any_of(l.begin(), l.end(), [&](const char* t) { return n.find(t) != std::string::npos; }); };
    auto ist = [&](std::initializer_list<const char*> l) { return std::any_of(l.begin(), l.end(), [&](const char* t) { return n == t; }); };
    if (hat({"glowstone", "sea_lantern", "redstone_wire", "torch", "repeater", "comparator", "infested", "command_block", "portal", "pumpkin_stem", "melon_stem", "candle", "flower_pot", "tripwire", "lever", "glass", "structure_"}) || ist({"bedrock", "barrier", "reinforced_deepslate", "slime", "honey_block", "tnt", "cake", "bed"})) return false;
    if (ist({"web"})) return w = {"sword", 0, true}, true;
    if (hat({"wool", "carpet"}) && !hat({"moss"})) return w = {"shears", 0, false}, true;
    if (hat({"concrete_powder", "suspicious_"}) || ist({"dirt", "coarse_dirt", "dirt_with_roots", "grass_block", "grass", "sand", "red_sand", "gravel", "clay", "farmland", "grass_path", "podzol", "mycelium", "soul_sand", "soul_soil", "mud", "muddy_mangrove_roots"})) return w = {"shovel", 0, false}, true;
    if (ist({"snow", "snow_layer"})) return w = {"shovel", 0, true}, true;
    if (hat({"leaves", "sculk", "wart_block", "moss_", "sponge"}) || ist({"hay_block", "dried_kelp_block", "target", "shroomlight"})) if (!hat({"mossy"})) return w = {"hoe", 0, false}, true;
    if (ist({"obsidian", "crying_obsidian", "netherite_block", "ancient_debris", "respawn_anchor"})) return w = {"pickaxe", 3, true}, true;
    if (hat({"diamond_", "emerald_", "redstone_ore"}) || ist({"gold_ore", "deepslate_gold_ore", "gold_block", "raw_gold_block"})) return w = {"pickaxe", 2, true}, true;
    if (hat({"iron_ore", "lapis_", "copper", "lightning_rod"}) || ist({"iron_block", "raw_iron_block"})) return w = {"pickaxe", 1, true}, true;
    if (hat({"piston", "shulker_box", "rail"}) || ist({"ice", "packed_ice", "blue_ice", "frosted_ice", "monster_egg"})) return w = {"pickaxe", 0, false}, true;
    if (hat({"stone", "cobble", "deepslate", "_ore", "andesite", "diorite", "granite", "basalt", "brick", "concrete", "terracotta", "prismarine", "purpur", "quartz", "furnace", "smoker", "anvil", "hopper", "cauldron", "iron_", "lantern", "chain", "brewing_stand", "enchanting_table", "ender_chest", "netherrack", "nylium", "tuff", "calcite", "amethyst", "coral_block", "spawner", "observer", "dispenser", "dropper", "heavy_weighted", "light_weighted"})
        && !hat({"jack_o"})) return w = {"pickaxe", 0, true}, true;
    if (ist({"magma", "bell", "coal_block", "bone_block", "crafter", "conduit"})) return w = {"pickaxe", 0, true}, true;
    if (hat({"_log", "_wood", "planks", "_stem", "hyphae", "fence", "door", "sign", "chest", "barrel", "bookshelf", "_shelf", "lectern", "_table", "composter", "loom", "beehive", "bee_nest", "campfire", "bamboo", "pumpkin", "melon", "ladder", "noteblock", "jukebox", "banner", "cocoa", "daylight_detector", "mushroom_block", "creaking_heart", "big_dripleaf", "wooden_", "jack_o", "mangrove_roots", "oak_", "spruce_", "birch_", "jungle_", "acacia_", "mangrove_", "cherry_", "crimson_", "warped_", "pale_oak"})
        && !hat({"sapling", "roots", "fungus", "propagule"})) return w = {"axe", 0, false}, true;
    return false;
}
std::string wesenName(const std::string& art, bool mensch, bool lebt) {
    static const struct { const char *innen, *name; } anders[]{{"zombie_pigman", "Zombified Piglin"}, {"evocation_illager", "Evoker"}, {"villager_v2", "Villager"}, {"zombie_villager_v2", "Zombie Villager"}, {"tropicalfish", "Tropical Fish"},
        {"ender_crystal", "End Crystal"}, {"fishing_hook", "Fishing Bobber"}, {"tnt", "Primed TNT"}, {"tnt_minecart", "Minecart with TNT"}, {"chest_minecart", "Minecart with Chest"}, {"hopper_minecart", "Minecart with Hopper"}, {"chest_boat", "Boat with Chest"}};
    for (auto& a : anders) if (art == a.innen) return a.name;
    return !art.empty() ? itemName(art) : mensch ? "Player" : lebt ? "Mob" : "Entity";
}
struct Infos { std::string titel, bild, werkzeug, stufe; int haken = -1; float leben = -1, hoechstens = 0; };  // haken: 1 = richtiges Werkzeug in der Hand, 0 = so fällt nichts heraus, 2 = falsches, der Block fällt trotzdem
bool wesenInfo(Infos& i, const welt::Blick& b) {
    std::vector<welt::Kasten> k;
    if (!g_info.wesen || !darf(g_infoFrei, b) || !welt::kaesten(k)) return false;
    const auto q = std::find_if(k.begin(), k.end(), [](const auto& w) { return w.trifft && !w.eigen; });
    if (q == k.end()) return false;
    i.titel = wesenName(q->art, q->mensch, q->lebt);
    if (q->mensch && q->nr) {
        std::vector<welt::Mitspieler> n;
        std::string egal;
        teile::geschuetzt([&] { if (welt::spieler(n)) for (auto& p : n) if (p.nr == q->nr) i.titel = ohneFarben(p.name); }, egal);  // Liste nicht lesbar: bleibt „Player“
    }
    if (g_info.herzen) { i.leben = q->leben; i.hoechstens = q->hoechstens; }
    return true;
}
bool blockInfo(Infos& i) {
    welt::Zielblock z;
    if (!g_info.bloecke || !welt::ziel(z)) return false;
    const std::string n = itemId(z.name);
    if (n.empty() || n == "air") return false;
    i.titel = itemName(n); i.bild = z.name;
    Werkzeug w{};
    if (!g_info.werkzeug || !werkzeugFuer(n, w)) return true;
    static constexpr const char* kStufe[]{"wooden", "stone", "iron", "diamond"};
    static constexpr const char* kText2[]{"", "Stone", "Iron", "Diamond"};
    const bool schere = !std::strcmp(w.art, "shears");
    i.werkzeug = schere ? "shears" : std::string(kStufe[w.stufe]) + "_" + w.art;
    i.stufe = (w.stufe ? std::string(kText2[w.stufe]) + " " : "") + itemName(w.art) + (w.stufe == 1 || w.stufe == 2 ? " or better" : "");
    welt::Habe h;
    std::string egal;
    if (!teile::geschuetzt([&] { if (!welt::habe(h)) h.hand.name = "?"; }, egal) || h.hand.name == "?") return true;  // Hand unbekannt: kein Zeichen
    const std::string in = h.hand.anzahl ? itemId(h.hand.name) : "";
    auto beginnt = [&](std::initializer_list<const char*> l) { return std::any_of(l.begin(), l.end(), [&](const char* t) { return in.starts_with(t); }); };
    const int kann = beginnt({"diamond_", "netherite_"}) ? 3 : beginnt({"iron_"}) ? 2 : beginnt({"stone_", "copper_"}) ? 1 : 0;
    const bool passt = schere ? in == "shears" : in.ends_with(std::string("_") + w.art) || (in == "shears" && !std::strcmp(w.art, "sword"));
    if (passt && kann >= w.stufe) i.haken = 1; else i.haken = w.noetig ? 0 : 2;
    return true;
}
void hudInfo(Leinwand& l, Modul& q, bool bearbeiten) {
    welt::Blick b;
    Infos i;
    if (!bearbeiten && g_listeAn && zustand(g_module[kListe]) == Zustand::An) return;  // liegt sonst unter der Player List
    const bool da = !g_flugAn && !spiel::freelookLaeuft() && welt::blick(b) && (wesenInfo(i, b) || blockInfo(i));
    if (!da && !bearbeiten) return;
    if (!da) { i = {}; i.titel = "Diamond Ore"; i.bild = "minecraft:diamond_ore"; if (g_info.werkzeug) { i.werkzeug = "iron_pickaxe"; i.stufe = "Iron Pickaxe or better"; i.haken = 1; } }
    constexpr float g = 1, p = 2, zeile = 20, rand = 10;
    const float bild = i.bild.empty() ? 0.f : 42.f;
    const bool leben = i.leben >= 0, reihen = leben && i.hoechstens > 0 && i.hoechstens <= 40;
    const int herzen = reihen ? static_cast<int>(std::ceil(i.hoechstens / 2)) : 0;
    auto zahl = [](float v) { char t[16]; std::snprintf(t, sizeof t, std::abs(v - std::round(v)) < .05f ? "%.0f" : "%.1f", v); return std::string(t); };
    const std::string werte = !leben ? "" : zahl(i.leben) + (i.hoechstens > 0 ? " / " + zahl(i.hoechstens) : "");
    const float zeichen = i.haken >= 0 ? 16 * g : 0, werk = i.werkzeug.empty() ? 0 : 24 * g + l.breite(i.stufe, false, p) + zeichen;
    const float breit = std::max({l.breite(i.titel, false, p), l.breite("Minecraft", false, p), werk, static_cast<float>(std::min(herzen, 10)) * 8 * p + (reihen ? p + 6 * g + l.breite(werte, false, p) : 0), leben && !reihen ? 24 * g + l.breite(werte, false, p) : 0});
    const float mb = std::round(breit + bild + 2 * rand), mh = std::round(2 * rand - 4 * g + zeile * (2 + (werk > 0) + (leben ? std::max(1.f, std::ceil(static_cast<float>(herzen) / 10)) : 0)));
    if (q.s.x == kMittig) l.ox += std::round((q.b - mb) / 2 * l.faktor);  // die Stelle wurde mit der Breite vom letzten Bild berechnet
    kasten(l, q, mb, mh);
    if (q.s.hintergrund) l.flaeche({0, 0, mb, mh}, {}, akz(kKarteAn), 2, static_cast<float>(q.s.ecken));
    const Rechteck r{0, 0, mb, mh};
    if (!i.bild.empty()) itemBild(l, i.bild, {std::round(r.x + rand - 2 * g), std::round(r.y + (mh - 36 * g) / 2), 36 * g, 36 * g});
    const float x = std::round(r.x + rand + bild);
    float y = r.y + rand - 2 * g;
    auto text = [&](const std::string& t, float ab, Farbe f) { l.text(t, x + ab, std::round(y + 15 * g), false, p, f, q.s.schatten); };
    text(i.titel, 0, hex(q.s.farbe));
    y += zeile;
    auto herz = [&](const char* name, float hx) { return itemBild(l, std::string("textures/ui/") + name, {std::round(hx), std::round(y), 9 * p, 9 * p}, {0, 0, 9, 9}) != itembilder::Stand::Fehlt; };
    if (reihen) {
        const int halbe = static_cast<int>(std::ceil(i.leben));
        for (int h = 0; h < herzen; ++h) {
            if (h && h % 10 == 0) y += zeile;
            const float hx = x + static_cast<float>(h % 10) * 8 * p;
            herz("heart_background", hx);
            if (halbe > 2 * h) herz(halbe > 2 * h + 1 ? "heart" : "heart_half", hx);
        }
        text(werte, static_cast<float>(herzen > 10 ? (herzen - 1) % 10 + 1 : herzen) * 8 * p + p + 6 * g, kNeben);
        y += zeile;
    } else if (leben) { herz("heart", x); text(werte, 24 * g, kWeiss); y += zeile; }
    if (werk > 0) {
        itemBild(l, "minecraft:" + i.werkzeug, {x - g, std::round(y - g), 20 * g, 20 * g});
        const Farbe zeichenFarbe = hex(i.haken == 1 ? 0x5FD35F : i.haken == 2 ? 0xFFB03A : 0xEF4444);
        text(i.stufe, 24 * g, i.haken < 0 ? kText : zeichenFarbe);
        const float zx = x + 24 * g + l.breite(i.stufe, false, p) + 6 * g, zy = std::round(y + 4 * g);
        const Farbe f = zeichenFarbe;
        if (i.haken == 1) { l.linie(zx, zy + 5 * g, zx + 4 * g, zy + 9 * g, p, f); l.linie(zx + 4 * g, zy + 9 * g, zx + 10 * g, zy + g, p, f); }
        if (i.haken == 0 || i.haken == 2) { l.linie(zx, zy + g, zx + 8 * g, zy + 9 * g, p, f); l.linie(zx + 8 * g, zy + g, zx, zy + 9 * g, p, f); }
        y += zeile;
    }
    const std::string& quelle = i.bild;  // Blöcke aus Add-ons tragen einen anderen Namen vor dem Doppelpunkt
    const size_t dp = quelle.find(':');
    text(dp == std::string::npos ? "Minecraft" : itemName(quelle.substr(0, dp)), 0, hex(0x6E7BFF));
}
// ---------- Food ----------
struct Speise { const char* id; int hunger; float satt; };
const Speise kSpeisen[]{{"apple", 4, 2.4f}, {"baked_potato", 5, 6}, {"beef", 3, 1.8f}, {"beetroot", 1, 1.2f}, {"beetroot_soup", 6, 7.2f}, {"bread", 5, 6}, {"carrot", 3, 3.6f}, {"chicken", 2, 1.2f}, {"chorus_fruit", 4, 2.4f},
    {"cod", 2, .4f}, {"cooked_beef", 8, 12.8f}, {"cooked_chicken", 6, 7.2f}, {"cooked_cod", 5, 6}, {"cooked_mutton", 6, 9.6f}, {"cooked_porkchop", 8, 12.8f}, {"cooked_rabbit", 5, 6}, {"cooked_salmon", 6, 9.6f}, {"cookie", 2, .4f},
    {"dried_kelp", 1, .6f}, {"enchanted_golden_apple", 4, 9.6f}, {"glow_berries", 2, .4f}, {"golden_apple", 4, 9.6f}, {"golden_carrot", 6, 14.4f}, {"honey_bottle", 6, 1.2f}, {"melon_slice", 2, 1.2f}, {"mushroom_stew", 6, 7.2f},
    {"mutton", 2, 1.2f}, {"poisonous_potato", 2, 1.2f}, {"porkchop", 3, 1.8f}, {"potato", 1, .6f}, {"pufferfish", 1, .2f}, {"pumpkin_pie", 8, 4.8f}, {"rabbit", 3, 1.8f}, {"rabbit_stew", 10, 12}, {"rotten_flesh", 4, .8f},
    {"salmon", 2, .4f}, {"spider_eye", 2, 3.2f}, {"suspicious_stew", 6, 7.2f}, {"sweet_berries", 2, .4f}, {"tropical_fish", 1, .2f}};
const Speise* speise(const std::string& id) { for (auto& s : kSpeisen) if (id == s.id) return &s; return nullptr; }
// Eine Keule, 9 x 9 Punkte, selbst gezeichnet. halb = 0 bis 2 halbe Keulen voll. nurRand = nur der goldene Rand der Sättigung
void keule(Leinwand& l, float x, float y, float p, int halb, bool nurRand, float deck) {
    static const char* const kBild[]{"..kkkk...", ".kbhhbk..", "kbhbbbbk.", "kbbbbbbk.", "kbbbbbbk.", ".kbbbbkk.", "..kkkkwwk", ".....kwwk", "......kk."};
    auto ton = [&](int s, int z) {  // Minecraft füllt seinen Balken von rechts, die halbe Keule ist also die rechte Hälfte
        const char c = kBild[z][s];
        const bool voll = s >= 4 ? halb > 0 : halb > 1;
        if (c == '.') return Farbe{};
        if (nurRand) return c == 'k' && voll ? mitDeck(kSatt, deck) : Farbe{};
        return mitDeck(c == 'k' ? kKeuleRand : !voll ? kKeuleLeer : c == 'w' ? kKeuleKnochen : c == 'h' ? kKeuleHell : kKeuleFleisch, deck);
    };
    for (int z = 0; z < 9; ++z) for (int s = 0; s < 9;) {
        const Farbe f = ton(s, z);
        int n = 1;
        while (s + n < 9) { const Farbe g = ton(s + n, z); if (g.r != f.r || g.g != f.g || g.b != f.b || g.a != f.a) break; ++n; }
        if (f.a > 0) l.flaeche({x + static_cast<float>(s) * p, y + static_cast<float>(z) * p, static_cast<float>(n) * p, p}, f);
        s += n;
    }
}
void hudEssen(Leinwand& l, Modul& q) {
    welt::Nahrung n;
    const bool da = welt::nahrung(n);
    static int gesagt = -100;
    if (da && std::exchange(gesagt, n.art) != n.art) dateien::log(dateien::datenOrdner(), "Food: Spielart " + std::to_string(n.art));
    if (!da || n.art == 1 || n.art == 6) return;  // Kreativ und Zuschauer haben keinen Hunger
    const Speise* s = nullptr;
    if (g_essen.vorschau) {
        welt::Habe h;
        try { if (welt::habe(h) && h.hand.anzahl) s = speise(itemId(h.hand.name)); } catch (const std::exception&) {}  // Items nicht lesbar: ohne Vorschau weiter
    }
    const int hunger = std::clamp(static_cast<int>(std::ceil(n.hunger)), 0, 20), danach = s ? std::min(20, hunger + s->hunger) : hunger;
    const float satt = std::min(n.saettigung, 20.f), sattDanach = s ? std::min(static_cast<float>(danach), satt + s->satt) : satt;
    constexpr float p = kKeuleMal, rand = 0, y = 0, zeile = -8;
    q.b = 81 * p; q.h = 9 * p;
    const float blink = .35f + .35f * std::sin(static_cast<float>(GetTickCount64() % 100000) / 1000 * 5);
    // Minecrafts eigene Bilder aus dem installierten Spiel, 9 x 9 Punkte. Ohne sie die selbst gezeichnete Keule
    bool fehlt = false;
    auto bild = [&](const char* name, float x, Farbe f, bool halb = false) {
        const float ab = halb ? 4.f : 0.f;
        if (itemBild(l, std::string("textures/ui/") + name, {x + ab * p, y, (9 - ab) * p, 9 * p}, {ab, 0, 9 - ab, 9}, f) == itembilder::Stand::Fehlt) fehlt = true;
        return !fehlt;
    };
    for (int i = 0; i < 10; ++i) {
        const float x = rand + static_cast<float>(9 - i) * 8 * p;
        auto teil = [&](float wert) { return std::clamp(static_cast<int>(std::ceil(wert - .01f)) - 2 * i, 0, 2); };
        auto voll = [&](int h, float deck) { if (h && !bild(h > 1 ? "hunger_full" : "hunger_half", x, mitDeck(kWeiss, deck))) keule(l, x, y, p, h, false, deck); };
        auto gold = [&](int h, float deck) { if (h && !bild("hunger_blink#rand", x, mitDeck(kSatt, deck), h == 1)) keule(l, x, y, p, h, true, deck); };
        const int jetzt = teil(static_cast<float>(hunger)), dann = teil(static_cast<float>(danach));
        if (dann > jetzt) voll(dann, blink);
        if (!g_essen.saettigung) continue;
        gold(teil(satt), 1);
        if (teil(sattDanach) > teil(satt)) gold(teil(sattDanach), blink);
    }
    if (!g_essen.zahlen) return;
    auto zahl = [](float v) { char t[16]; std::snprintf(t, sizeof t, std::abs(v - std::round(v)) < .05f ? "%.0f" : "%.1f", v); return std::string(t); };
    const std::string links = zahl(static_cast<float>(hunger)) + (g_essen.saettigung ? " | " + zahl(satt) : ""), rechts = s ? "+" + std::to_string(s->hunger) + (g_essen.saettigung ? " | +" + zahl(s->satt) : "") : "";
    l.text(links, rand + 2, zeile, false, 2, hex(q.s.farbe), q.s.schatten);
    if (!rechts.empty()) l.text(rechts, q.b - rand - 2 - l.breite(rechts, false, 2), zeile, false, 2, kVoll, q.s.schatten);
}

// ---------- Notizen ----------
// Zeilen eines Textes als Anfang und Ende, umgebrochen am letzten Leerzeichen
std::vector<std::pair<size_t, size_t>> notizZeilen(const Leinwand& l, const std::string& t, float breit) {
    std::vector<std::pair<size_t, size_t>> z;
    size_t ab = 0, luecke = std::string::npos;
    float b = 0;
    for (size_t i = 0; i < t.size();) {
        if (t[i] == '\n') { z.push_back({ab, i}); ab = ++i; luecke = std::string::npos; b = 0; continue; }
        size_t n = 1;
        while (i + n < t.size() && (t[i + n] & 0xC0) == 0x80) ++n;
        b += l.breite(t.substr(i, n), false, 2);
        if (b > breit && i > ab && t[i] != ' ') {
            const size_t bis = luecke == std::string::npos ? i : luecke + 1;
            z.push_back({ab, bis});
            i = ab = bis; luecke = std::string::npos; b = 0;
            continue;
        }
        if (t[i] == ' ') luecke = i;
        i += n;
    }
    z.push_back({ab, t.size()});
    return z;
}
void hudNotiz(Leinwand& l, Modul& q, bool bearbeiten) {
    std::vector<std::string> z;
    for (auto& n : g_notizen) if (n.fest) {
        if (!z.empty()) z.push_back("");
        for (auto [a, b] : notizZeilen(l, n.text, 340)) if (z.size() < 24) z.push_back(n.text.substr(a, b - a));
    }
    if (z.empty() && !bearbeiten) return;
    hudZeilen(l, q, z);
}

// ---------- F3 ----------
std::string speicher() {
    static ULONGLONG zeit = 0;
    static std::string s;
    if (GetTickCount64() - zeit > 1000) {
        PROCESS_MEMORY_COUNTERS c{};
        if (K32GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof c)) s = std::to_string(c.WorkingSetSize >> 20) + " MB";
        zeit = GetTickCount64();
    }
    return s;
}
void f3Malen(Leinwand& l, float B) {
    static const char* const kSeite[]{"bottom", "top", "north", "south", "west", "east"};
    static const char* const kDimension[]{"Overworld", "Nether", "The End"};
    static const char* const kRichtung[]{"south (+Z)", "west (-X)", "north (-Z)", "east (+X)"};
    std::vector<std::string> links, rechts;
    char t[160];
    auto dazu = [&](std::vector<std::string>& z, const char* form, auto... w) { std::snprintf(t, sizeof t, form, w...); z.push_back(t); };
    links.push_back("Minecraft " + g_spielVersion + " (Basalt " BASALT_VERSION ")");
    dazu(links, "%ld fps", std::lround(overlay::fps()));
    welt::Blick b;
    if (welt::blick(b)) {
        const float fuss = b.y - 1.62f;
        const int x = static_cast<int>(std::floor(b.x)), y = static_cast<int>(std::floor(fuss + .01f)), z = static_cast<int>(std::floor(b.z));
        links.push_back("");
        dazu(links, "XYZ: %.3f / %.5f / %.3f", b.x, fuss, b.z);
        dazu(links, "Block: %d %d %d", x, y, z);
        dazu(links, "Chunk: %d %d %d in %d %d %d", x & 15, y & 15, z & 15, x >> 4, y >> 4, z >> 4);
        dazu(links, "Facing: %s (%.1f / %.1f)", kRichtung[static_cast<int>(std::floor(b.drehung / 90 + .5f)) & 3], std::remainder(b.drehung, 360.f), b.neigung);
        spiel::Ort o;
        std::string grund;
        bool da = false;
        if (teile::geschuetzt([&] { da = spiel::biomDa() && spiel::ort(o); }, grund) && da && !o.biom.empty()) links.push_back("Biome: " + biomName(o.biom));
        links.push_back("");
        links.push_back(std::string("Dimension: ") + kDimension[std::clamp(b.dimension, 0, 2)]);
        if (b.oben > b.unten) dazu(links, "Height: %d to %d", b.unten, b.oben - 1);
        if (!b.welt.empty()) links.push_back("World: " + b.welt);
        welt::Zielblock q;
        da = false;
        if (teile::geschuetzt([&] { da = welt::ziel(q); }, grund) && da) {
            rechts.push_back("Targeted Block");
            rechts.push_back(q.name.empty() ? "unknown" : q.name);
            dazu(rechts, "%d, %d, %d", q.ort[0], q.ort[1], q.ort[2]);
            rechts.push_back(std::string("Side: ") + kSeite[q.seite]);
        }
    }
    if (!rechts.empty()) rechts.insert(rechts.begin(), "");
    rechts.insert(rechts.begin(), {"Memory: " + speicher(), "Display: " + std::to_string(std::lround(l.bildB)) + "x" + std::to_string(std::lround(l.bildH))});
    const float g = 2 * static_cast<float>(g_f3.groesse) / 100, zh = 10 * g;
    for (int s = 0; s < 2; ++s) {
        float y = 4;
        for (auto& z : s ? rechts : links) {
            if (!z.empty()) {
                const float b2 = l.breite(z, false, g), x = s ? std::round(B - 4 - b2 - 2 * g) : 4;
                l.flaeche({x, y, b2 + 2 * g, zh}, kZeileGrau);
                l.text(z, x + g, std::round(y + 8 * g), false, g, kText, false);
            }
            y += zh;
        }
    }
}

// ---------- Spielerliste ----------
std::string kuerzen(std::string t, size_t n);
void listeMalen(Leinwand& l, float B, float H) {
    std::vector<welt::Mitspieler> n;
    if (!welt::spieler(n)) return;
    for (auto& s : n) s.name = ohneFarben(s.name);
    std::sort(n.begin(), n.end(), [](const auto& a, const auto& b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
    const float g = static_cast<float>(g_liste.groesse) / 100, zh = 22 * g, oben = 20;
    std::string ort;  // Name des Servers oder der Welt, ohne ihn fehlt nur diese Zeile
    if (g_liste.welt) { std::string grund; welt::Blick w; bool da = false; if (teile::geschuetzt([&] { da = welt::blick(w); }, grund) && da) ort = kuerzen(ohneFarben(w.welt), 40); }
    const float kopf = (g_liste.zahl ? zh : 0) + (ort.empty() ? 0 : zh);
    const size_t platz = static_cast<size_t>(std::max(1.f, (H * .75f - oben - kopf) / (zh + 2)));
    const size_t jeSpalte = std::max<size_t>(1, std::min<size_t>(20, platz)), spalten = std::max<size_t>(1, (n.size() + jeSpalte - 1) / jeSpalte), zeilen = std::min(jeSpalte, std::max<size_t>(1, n.size()));
    const std::string titel = std::to_string(n.size()) + (n.size() == 1 ? " player" : " players");
    float breit = std::max(160 * g, std::max(g_liste.zahl ? l.breite(titel, false, 2 * g) + 12 : 0, ort.empty() ? 0 : l.breite(ort, false, 2 * g) + 12));
    for (auto& s : n) breit = std::max(breit, l.breite(s.name, false, 2 * g) + 16 * g);
    const float b = breit * static_cast<float>(spalten) + 2 * static_cast<float>(spalten - 1) + 8, h = kopf + static_cast<float>(zeilen) * (zh + 2) + 6, x0 = std::round((B - b) / 2);
    l.flaeche({x0, oben, b, h}, kListeHinten);
    if (!ort.empty()) mitte(l, ort, {x0, oben + 2, b, zh}, false, 2 * g, kWeiss);
    if (g_liste.zahl) mitte(l, titel, {x0, oben + 2 + (ort.empty() ? 0 : zh), b, zh}, false, 2 * g, ort.empty() ? kText : kNeben);
    for (size_t i = 0; i < n.size(); ++i) {
        const Rechteck r{x0 + 4 + static_cast<float>(i / jeSpalte) * (breit + 2), oben + kopf + 4 + static_cast<float>(i % jeSpalte) * (zh + 2), breit, zh};
        l.flaeche(r, kListeZeile);
        l.text(n[i].name, r.x + 8 * g, std::round(r.y + 16 * g), false, 2 * g, g_liste.rollen && n[i].rolle >= 0 ? hex(g_liste.farbe[n[i].rolle]) : kText);
    }
}

// ---------- Inhalt einer Shulkerkiste ----------
void shulkerMalen(Leinwand& l, float B, float H) {
    shulker::Inhalt k;
    if (!shulker::gezeigt(k)) return;
    const float g = static_cast<float>(g_shulkerGroesse) / 100, f = kKisteFach * g, rand = kKisteRand * g, b = 9 * f + 2 * rand, h = 3 * f + 2 * rand;
    // Über dem Zeiger, denn Minecrafts Hinweis steht daneben und darunter. Passt es nicht, darunter
    float x = std::round(std::clamp(m.x - b / 2, 4.f, std::max(4.f, B - b - 4))), y = std::round(m.y - h - 40 * g);
    if (y < 4) y = std::round(std::min(m.y + 260, H - h - 4));
    l.flaeche({x, y, b, h}, hex(0xC6C6C6), kPlatteRand, 2, 5);
    for (int i = 0; i < 27; ++i) {
        const Rechteck r{x + rand + static_cast<float>(i % 9) * f + 2, y + rand + static_cast<float>(i / 9) * f + 2, f - 4, f - 4};
        l.flaeche(r, kFachRahmen);
        l.flaeche({r.x, r.y, r.b, 2}, kTiefDunkel); l.flaeche({r.x, r.y, 2, r.h}, kTiefDunkel);
        l.flaeche({r.x, r.y + r.h - 2, r.b, 2}, grau(1, .5f)); l.flaeche({r.x + r.b - 2, r.y, 2, r.h}, grau(1, .5f));
        const auto& d = k.fach[i];
        if (!d.anzahl) continue;
        const float p = kKisteBild * g;
        if (itemBild(l, d.name, {std::round(r.x + (r.b - p) / 2), std::round(r.y + (r.h - p) / 2), p, p}) == itembilder::Stand::Fehlt) {  // kein Bild: der Name, Wort für Wort untereinander
            std::string w = itemName(d.name);
            float ty = r.y + 14 * g;
            for (size_t a = 0; a < w.size() && ty < r.y + r.h - 16 * g;) {
                const size_t e = std::min(w.find(' ', a), w.size());
                std::string t = w.substr(a, e - a);
                while (!t.empty() && l.breite(t, false, g) > r.b - 6) t.pop_back();
                l.text(t, r.x + 4, std::round(ty), false, g, kWeiss);
                ty += 11 * g; a = e + 1;
            }
        }
        if (d.anzahl > 1) { const std::string t = std::to_string(d.anzahl); const float gr = 3 * g; l.text(t, std::round(r.x + r.b - l.breite(t, false, gr)), std::round(r.y + r.h - 4 * g), false, gr, kWeiss); }
    }
}

// Nur im HUD-Editor: so breit ist der Chat, die neueste Zeile sitzt unten
void hudChat(Leinwand& l, const Modul& q) {
    l.flaeche({0, 0, q.b, q.h}, grau(0, .5f));
    const float zeile = q.h / 5, mal = zeile / 14;
    const char* t[]{"<Steve> Hello!", "<Alex> Nice house", "<Steve> Thanks", "<Alex> Where are you?", "Your chat"};
    for (int i = 0; i < 5; ++i) l.text(t[i], zeile * .25f, (static_cast<float>(i) + .75f) * zeile, false, mal, kText);
}
void hudInhalt(Leinwand& l, int nr, bool bearbeiten) {
    auto& q = g_module[nr];
    if (nr == 0) hudText(l, q, std::to_string(std::lround(overlay::fps())) + " FPS", "000 FPS");
    else if (nr == 1) hudText(l, q, std::to_string(eingabe::klicks(0)) + " | " + std::to_string(eingabe::klicks(1)) + " CPS", "0 | 0 CPS");
    else if (nr == kOrt) hudOrt(l, q, bearbeiten);
    else if (nr == kUhr) hudUhr(l, q);
    else if (nr == kRuestung) hudRuestung(l, q, bearbeiten);
    else if (nr == kZaehler) hudZaehler(l, q, bearbeiten);
    else if (nr == kEffekte) hudEffekte(l, q, bearbeiten);
    else if (nr == kKarte) hudKarte(l, q, bearbeiten);
    else if (nr == kEssen) hudEssen(l, q);
    else if (nr == kNotiz) hudNotiz(l, q, bearbeiten);
    else if (nr == kInfo) hudInfo(l, q, bearbeiten);
    else if (nr == kChat) hudChat(l, q);
    else if (nr == kRennen) {
        std::string t;
        for (int i = 0; g_umschalterZeigen && i < eingabe::kHalten; ++i) if (eingabe::gehalten(i)) t += (t.empty() ? "" : ", ") + std::string(g_umschalter[i].an);
        if (bearbeiten && t.empty()) t = "Sprinting";
        if (!t.empty()) hudText(l, q, t, "");
    }
    else hudTasten(l, q);
}
// Fadenkreuz aus ganzen Punkten um die Mitte. Der Rand liegt nur neben den Punkten, sonst schiene er bei wenig Deckkraft durch
// Durchsichtig vor einer bekannten Farbe, für die Vorschau. Gleiche Rechnung wie im Shader (Art 9)
Farbe durchFarbe(Farbe c, Farbe h) {
    const float s = std::max({c.r, c.g, c.b}) - std::min({c.r, c.g, c.b});
    auto eins = [&](float v, float w) { return std::lerp(w, v * (1 - w * (1 - .5f * s)), c.a); };
    return {eins(c.r, h.r), eins(c.g, h.g), eins(c.b, h.b), 1};
}
void kreuzMalen(Leinwand& l, const Form& f, float mx, float my, float p, Farbe farbe, bool rand, bool durch = false) {
    rand = rand && !durch;
    const float x0 = std::floor(mx - kPunkte * p / 2 + .01f), y0 = std::floor(my - kPunkte * p / 2 + .01f), d = std::max(1.f, std::round(p / 3));
    auto an = [&](int x, int y) { return x >= 0 && y >= 0 && x < kPunkte && y < kPunkte && (f[static_cast<size_t>(y)] >> x & 1); };
    const Farbe dunkel = grau(0, farbe.a * .8f);
    for (int y = 0; y < kPunkte; ++y) for (int x = 0; x < kPunkte; ++x) {
        if (!an(x, y)) continue;
        const float px = x0 + static_cast<float>(x) * p, py = y0 + static_cast<float>(y) * p;
        if (rand) for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
            if (an(x + dx, y + dy)) continue;
            if (dx && dy && (an(x + dx, y) || an(x, y + dy))) continue;  // Innenecke, gehört schon zum Nachbarn
            l.flaeche({dx < 0 ? px - d : dx ? px + p : px, dy < 0 ? py - d : dy ? py + p : py, dx ? d : p, dy ? d : p}, dunkel);
        }
        int n = 1;
        if (!rand) while (an(x + n, y)) ++n;  // ganze Strecke auf einmal
        const Rechteck q{px, py, p * static_cast<float>(n), p};
        if (durch) l.durchsichtig(q, farbe); else l.flaeche(q, farbe);
        if (!rand) x += n - 1;
    }
}
bool kreuzDran() { return !g_alleAus && zustand(g_module[kKreuz]) == Zustand::An && !eingabe::imSpielmenue(); }
bool g_kreuzTrifft = false;  // in diesem Bild
bool kreuzTrifftAn() { return g_kreuz.treffer && kreuzDran() && welt::fehler(welt::Wesen).empty(); }
// Würde ein Schlag jetzt ein Lebewesen treffen? Das sagt Minecraft selbst. Geht das Lesen schief, bleibt das Fadenkreuz einfach in seiner Farbe
bool kreuzTrifft() {
    static bool kaputt = false;
    if (kaputt || !kreuzTrifftAn()) return false;
    bool ja = false;
    std::string grund;
    if (teile::geschuetzt([&] {
        welt::Blick b;
        std::vector<welt::Kasten> k;
        if (!welt::blick(b) || !darf(g_kreuzFrei, b) || !welt::kaesten(k)) return;
        ja = std::any_of(k.begin(), k.end(), [](const auto& q) { return q.trifft && !q.eigen && (q.lebt || q.mensch); });
    }, grund)) return ja;
    kaputt = true;
    dateien::log(dateien::datenOrdner(), "Fadenkreuz: Trefferfarbe aus, " + grund);
    melde("Hit Color", "Error, turned off", &atlas::kreuz_klein);
    return false;
}
void kreuzHud(Leinwand& l, float B, float H) {
    if (g_szene != Szene::Spiel || !kreuzDran() || !spiel::kreuzGefragt()) return;
    auto& q = g_module[kKreuz];
    const size_t vorher = l.stuecke.size();
    std::string grund;
    if (teile::geschuetzt([&] {
        if (teile::kaputtSchalter(g_einst, q.id) == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        const bool echt = !g_kreuz.art;
        if (echt && !spiel::kreuzAusgelassen()) return;  // Minecraft hat seins gerade selbst gezeichnet
        // Mitte wie bei Minecraft: dessen Bild ist 16 breit, der mittlere Punkt der achte, und es sitzt auf ganzen GUI-Punkten
        float gb, gh;
        if (const float grob = guiGroesse(l.bildB, l.bildH); !spiel::guiMass(gb, gh) || std::abs(l.bildB / gb - l.bildH / gh) > .1f) { gb = l.bildB / grob; gh = l.bildH / grob; }
        const float punkt = B / gb, mx = (std::trunc(gb / 2 - 8) + 7.5f) * punkt, my = (std::trunc(gh / 2 - 8) + 7.5f) * H / gh;
        const bool trifft = g_kreuzTrifft || echt;
        if (echt) kreuzMalen(l, kFormen[0], mx, my, punkt, hex(g_kreuz.trefferFarbe), false, g_kreuz.trefferDurch);
        else kreuzMalen(l, g_kreuz.form, mx, my, static_cast<float>(g_kreuz.groesse), hex(trifft ? g_kreuz.trefferFarbe : g_kreuz.farbe, g_kreuz.deckkraft / 100.f), g_kreuz.rand, g_kreuz.art == 1 && (!trifft || g_kreuz.trefferDurch));
    }, grund)) return;
    l.stuecke.resize(vorher);
    spiel::kreuzWeg(false);
    g_v->defekt(q.id, grund);
    melde(q.name, "Error, turned off", &q.klein);
}

// Anzeigen ohne festen Platz. Fehler im Betrieb: nur dieses Teil abschalten
void frei(Leinwand& l, int nr, bool dran, const std::function<void()>& male) {
    auto& q = g_module[nr];
    if (g_szene != Szene::Spiel || !dran || zustand(q) != Zustand::An) return;
    const size_t vorher = l.stuecke.size();
    std::string grund;
    if (teile::geschuetzt([&] {
        if (teile::kaputtSchalter(g_einst, q.id) == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        male();
    }, grund)) return;
    l.stuecke.resize(vorher);
    g_v->defekt(q.id, grund);
    melde(q.name, "Error, turned off", &q.klein);
}

// Sitzt die Minimap oben in einer Ecke, rücken Minecrafts Meldungen daneben (steht im Pack, wirkt also nach einem Neustart)
void meldungenPruefen(float B) {
    const auto& q = g_module[kKarte];
    int soll = 0;
    if (zustand(q) == Zustand::An) {
        const float b = kKartenKante * q.s.groesse / 100.f, x = q.s.x > 8000 ? B - b - 8 : std::clamp(q.s.x, 0.f, std::max(0.f, B - b));
        const bool rechts = x + b / 2 > B / 2;
        const int p = static_cast<int>(std::ceil((rechts ? B - x + 8 : x + b + 8) * 100 / B));
        if (q.s.y < 150 && p <= 45) soll = rechts ? p : -p;
    }
    if (soll == g_meldungen) return;
    g_meldungen = soll;
    merken();
}
// Linke obere Ecke einer Anzeige. 9000 = rechts bzw. Minecrafts Platz für den Chat
float hudX(const Modul& q, float b, float B) { return std::clamp(q.s.x > 8000 ? B - b - 8 : q.s.x == kMittig ? (B - b) / 2 : q.s.x, 0.f, std::max(0.f, B - b)); }
float hudY(const Modul& q, float h, float H) { return std::clamp(q.s.y > 8000 ? H - h - g_unten : q.s.y, 0.f, std::max(0.f, H - h)); }
bool chatBeweglich() { return g_beimStart.pack && g_javaUi == packs::Stand::An; }  // ohne unser Pack sitzt der Chat woanders
// Der Chat gehört Minecraft, wir sagen ihm nur jedes Bild, wie weit er verschoben ist
void chatBild(const Leinwand& l, float S, float B, float H) {
    auto& q = g_module[kChat];
    const float gui = guiGroesse(l.bildB, l.bildH), k = gui / S;
    q.b = 320 * k * static_cast<float>(g_chat.breite) / 100; q.h = 54 * k * static_cast<float>(g_chat.schrift) / 100;
    g_unten = 40 * k;
    if (zustand(q) != Zustand::An) { g_chatWeg = false; return; }
    if (chatBeweglich()) spiel::chatOrt(std::round(hudX(q, q.b, B) * S) / gui, std::round((hudY(q, q.h, H) + q.h + g_unten - H) * S) / gui);
    spiel::chatWeg(g_chatWeg);
}
// An der Ecke ziehen: gleiches Verhältnis, in Schritten von 5 %
void eckeZiehen(Modul& q, int nr, float B) {
    auto& e = g_ecke;
    const float vx = (q.s.x == kMittig ? 2 * (m.x - B / 2) : m.x - e.x) - e.vx, vy = m.y - e.y - e.vy;
    const float f = nr == kChat ? vx / e.b : (vx * e.b + vy * e.h) / (e.b * e.b + e.h * e.h);  // der Chat wächst nach oben, da zählt nur die Breite
    auto neu = [&](int alt, int hoechstens) { return std::clamp(static_cast<int>(std::lround(static_cast<float>(alt) * f / 5)) * 5, 50, hoechstens); };
    if (nr != kChat) { q.s.groesse = neu(e.groesse, 200); return; }
    g_chat.breite = neu(e.groesse, 150);
    g_chat.schrift = neu(e.schrift, 100);
    if (q.s.y <= 8000) q.s.y = std::max(0.f, e.y + e.h * (1 - static_cast<float>(g_chat.schrift) / static_cast<float>(e.schrift)));  // unten bleibt unten
}
Rechteck fertigKnopf(float B, float H) { return {std::round(B / 2) - 131, std::round(H / 2) + 70, 262, 46}; }  // unter dem Fadenkreuz, über Minecrafts Chat
void hud(Leinwand& l, float S, float B, float H, bool bearbeiten) {
    g_schirmB = B; g_schirmH = H;
    if (!bearbeiten) meldungenPruefen(B);
    for (int i = 0; i < kAnzahl; ++i) {
        auto& q = g_module[i];
        if (!q.hud || zustand(q) != Zustand::An) { q.da = 0; continue; }
        // „Food“ auf Minecrafts Hungerbalken: 10 Punkte rechts der Mitte, 40 über dem unteren Rand, in der Größe von Minecrafts Oberfläche
        const bool fest = i == kEssen;
        if (fest && bearbeiten) continue;  // lässt sich nicht verschieben, gehört also nicht in den Editor
        if (i == kChat && (!bearbeiten || !chatBeweglich())) continue;  // den echten zeichnet Minecraft
        const float gui = guiGroesse(l.bildB, l.bildH);
        const float g = fest ? gui / kKeuleMal / S : q.s.groesse / 100.f;
        const float x = fest ? (std::floor(l.bildB / 2) + gui * 10) / S : hudX(q, q.b * g, B), y = fest ? (std::floor(l.bildH / gui) - 40) * gui / S : hudY(q, q.h * g, H);
        const size_t vorher = l.stuecke.size();
        const float da = bearbeiten || !g_aus.bewegung ? 1.f : weich(q.da);
        q.da = std::min(1.f, q.da + g_dt / kZeit);
        l.faktor = S * g; l.ox = std::round(x * S); l.oy = std::round(y * S + (fest ? 0 : (1 - da) * 14 * S)); l.deck = da;
        std::string grund;
        const bool ok = teile::geschuetzt([&] {
            if (teile::kaputtSchalter(g_einst, q.id) == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
            hudInhalt(l, i, bearbeiten);
        }, grund);
        l.faktor = S; l.ox = l.oy = 0; l.deck = 1;
        if (!ok) {  // Fehler im Betrieb: nur dieses Teil abschalten und Bescheid geben
            l.stuecke.resize(vorher);
            g_v->defekt(q.id, grund);
            melde(q.name, "Error, turned off", &q.klein);
            continue;
        }
        if (!bearbeiten) continue;
        const Rechteck r{x, y, q.b * g, q.h * g};
        const float oben = y >= 22 ? y - 20 : y + r.h + 3;
        const Rechteck stift{std::max(2.f, x - 2), oben, 20, 20}, weg{x + r.b - 16, oben, 20, 20}, ecke{x + r.b - 10, y + r.h - 10, 12, 12};
        if (ueber(r) || g_ziehModul == i || g_ecke.nr == i) l.flaeche(r, {}, grau(1, .7f), 2);
        if (fertigKnopf(B, H).drin(m.x, m.y) && g_ziehModul < 0 && g_ecke.nr < 0) {}  // der Knopf geht vor, sonst käme man unter einer großen Anzeige nicht mehr heraus
        else if (klick(stift) || rechts(r)) oeffne(i);
        else if (klick(weg)) schalte(q);
        else if (klick(ecke)) {
            if (q.s.x > 8000) q.s.x = x;  // klebt sonst rechts und liefe der Maus davon
            g_ecke = {i, x, y, r.b, r.h, 0, 0, i == kChat ? g_chat.breite : q.s.groesse, g_chat.schrift};
            g_ecke.vx = (q.s.x == kMittig ? 2 * (m.x - B / 2) : m.x - x) - r.b; g_ecke.vy = m.y - y - r.h;
        }
        else if (klick(r)) { g_ziehModul = i; g_ziehX = m.x - x; g_ziehY = m.y - y; }
        l.symbol(atlas::stift, stift.x, stift.y, 1, kText);
        l.text("X", weg.x + 4, weg.y + 16, true, 2, kWeg);
        l.flaeche(ecke, ueber(ecke) || g_ecke.nr == i ? kWeiss : grau(1, .6f), grau(0, .7f), 2);
        if (g_ecke.nr == i) {
            eckeZiehen(q, i, B);
            const std::string t = std::to_string(i == kChat ? g_chat.breite : q.s.groesse) + " %";
            const Rechteck schild{std::clamp(ecke.x - 26, 0.f, B - 64), std::max(0.f, ecke.y - 34), 64, 26};
            l.flaeche(schild, grau(0, .8f)); mitte(l, t, schild, false, 2, kWeiss);
            if (!m.links) {
                if (i == kChat && (g_chat.breite != g_ecke.groesse || g_chat.schrift != g_ecke.schrift)) melde("Chat", "New size after a restart", &q.klein);
                g_ecke.nr = -1; merken();
            }
        }
        if (g_ziehModul == i) {
            auto raster = [](float v) { return std::round(v / kRaster) * kRaster; };
            q.s.x = std::clamp(raster(m.x - g_ziehX), 0.f, std::max(0.f, B - r.b));
            if (i == kInfo && std::abs(q.s.x + r.b / 2 - B / 2) < 12) q.s.x = kMittig;
            q.s.y = std::clamp(raster(m.y - g_ziehY), 0.f, std::max(0.f, H - r.h));
            if (!m.links) { g_ziehModul = -1; merken(); }
        }
    }
}

// ---------- HUD-Editor ----------
void editorZu() {
    const int nr = std::exchange(g_editorVon, -1);
    if (nr >= 0) oeffne(nr); else geheZu(Seite::Alle);
}
void editor(Leinwand& l, float B, float H) {
    const Rechteck k = fertigKnopf(B, H);
    mitte(l, "Drag to move    Corner: resize    Pen: settings    X: turn off", {k.x - 189, k.y - 30, 640, 20}, true, 1, kText);
    if (knopf(l, "Done", k)) editorZu();
}

// ---------- Trash Slot: ganzes Inventar leeren ----------
// Minecraft hat dafür keine eigene Aktion. Umschalt + Klick auf das Löschfeld legt deshalb jeden Stapel einzeln hinein, wie von Hand mit der Maus
struct Leeren {
    bool an = false, sicher = false;   // sicher = das erste Feld ist wirklich leer geworden, die Felder liegen also da, wo wir denken
    bool hotbar = false, um = false;   // nur die Schnellleiste; um = Ansicht umgeschaltet, am Ende zurück
    int ansicht = 0;                   // 0 mit Rezeptbuch, 1 nur Inventar (75 weiter links), 2 großes Kreativ-Inventar (nur die Schnellleiste, 22 tiefer)
    int schritt = 0, mal = 0, zx = 0, zy = 0;
    float gui = 1, mx = 0, my = 0;
    int extra = 0; float ex = 0;       // Klick auf einen Ansichts-Knopf oben: 3 hin, 2 drücken, 1 loslassen
    const char *text = nullptr, *warum = nullptr;  // danach fertig
    size_t nr = 0;
    ULONGLONG zeit = 0, bis = 0;       // bis = so lange auf das Inventar warten, es wird erst auf Nachfrage gelesen
    std::vector<int> felder;
} g_leeren;
constexpr ULONGLONG kLeerTakt = 40;    // ms je Schritt: hin, drücken, loslassen
constexpr float kNurInventar = 110.f, kAllesKreativ = -17.5f, kAnsichtHoch = -93.f;  // Knöpfe für die Ansicht, von der Mitte aus
void leerenEnde(const char* text, const char* warum) {
    if (g_leeren.schritt % 3 == 2 || g_leeren.extra == 1) eingabe::druecken(false);
    g_leeren = {};
    melde("Trash Slot", text, &atlas::eimer_klein);
    dateien::log(dateien::datenOrdner(), std::string("Inventar leeren: ") + warum);
}
void leerenStart(float x, float y, float b, float h, bool hotbar) {
    const float gui = guiGroesse(b, h);
    if (g_leeren.an || g_serverSicher || std::abs(x - (b / 2 + 180 * gui)) > 16 * gui || std::abs(y - (h / 2 + 68 * gui)) > 16 * gui) return;
    g_leeren = {};
    g_leeren.an = true; g_leeren.hotbar = hotbar; g_leeren.gui = gui; g_leeren.mx = b / 2; g_leeren.my = h / 2; g_leeren.zeit = GetTickCount64() + (hotbar ? 100 : 500); g_leeren.bis = GetTickCount64() + 2000;
    melde("Trash Slot", hotbar ? "Clearing hotbar, move the mouse to stop" : "Clearing, move the mouse to stop", &atlas::eimer_klein);
}
void leeren(float x, float y) {  // jedes Bild
    auto& q = g_leeren;
    if (!q.an) return;
    if (!eingabe::imSpielmenue() || !eingabe::vorn() || eingabe::unten(VK_ESCAPE)) { leerenEnde("Stopped", "Inventar zu"); return; }
    const ULONGLONG jetzt = GetTickCount64();
    if (jetzt < q.zeit) return;
    if (eingabe::unten(VK_LSHIFT) || eingabe::unten(VK_RSHIFT)) { q.zeit = jetzt + 100; return; }  // sonst wären es Umschalt-Klicks
    if ((q.schritt || (q.extra && q.extra < 3)) && (std::abs(x - static_cast<float>(q.zx)) > 10 || std::abs(y - static_cast<float>(q.zy)) > 10)) { leerenEnde("Stopped", "Maus bewegt"); return; }
    auto voll = [&](std::vector<int>& f) {
        welt::Habe h;
        f.clear();
        if (!welt::habe(h)) return false;
        for (int i = 0; i < (q.hotbar ? 9 : 36); ++i) if (h.belegt >> i & 1) f.push_back(i);
        return true;
    };
    auto hin = [&](float gx, float gy) { q.zx = static_cast<int>(q.mx + gx * q.gui); q.zy = static_cast<int>(q.my + gy * q.gui); eingabe::zeigerAuf(q.zx, q.zy); };
    q.zeit = jetzt + kLeerTakt;
    if (q.extra) {
        if (q.extra == 3) hin(q.ex, kAnsichtHoch); else eingabe::druecken(q.extra == 2);
        if (!--q.extra) { q.zeit = jetzt + 400; if (q.text) leerenEnde(q.text, q.warum); }
        return;
    }
    auto ende = [&](const char* text, const char* warum) {
        if (!q.um) { leerenEnde(text, warum); return; }
        q.schritt = 0; q.text = text; q.warum = warum; q.ex = kAllesKreativ; q.extra = 3;
    };
    if (q.nr >= q.felder.size()) {  // Anfang oder eine Runde fertig: nachsehen, was noch da ist
        if (!voll(q.felder)) { if (jetzt < q.bis) { q.zeit = jetzt + 50; return; } ende("Could not read your inventory", "Inventar nicht lesbar"); return; }
        if (q.felder.empty()) { ende(q.hotbar ? "Hotbar is empty" : "Inventory is empty", q.hotbar ? "Hotbar fertig" : "fertig"); return; }
        if (q.mal++ == 3) { ende("Some items are left", "Rest bleibt liegen"); return; }
        q.nr = 0; q.schritt = 0; q.bis = jetzt + 6000;
    }
    const int feld = q.felder[q.nr];
    switch (q.schritt++) {
        case 0:
            if (q.ansicht == 2) hin(-72 + 18 * static_cast<float>(feld), 91);
            else hin((q.ansicht ? -72.f : 3.f) + 18 * static_cast<float>(feld % 9), feld < 9 ? 69 : 12 + 18 * static_cast<float>(feld / 9 - 1));
            break;
        case 3: hin(180, 68); break;
        case 1: case 4: eingabe::druecken(true); break;
        case 2: eingabe::druecken(false); break;
        case 5: eingabe::druecken(false); if (!q.sicher) q.zeit = jetzt + 700; break;
        default:
            q.schritt = 0; q.zeit = jetzt;
            if (!q.sicher) {
                std::vector<int> f;
                if (voll(f) && std::find(f.begin(), f.end(), feld) == f.end()) q.sicher = true;
                else if (q.ansicht == 0) { q.ansicht = 1; return; }
                else if (q.hotbar && q.ansicht == 1) { q.ansicht = 2; return; }
                else if (!q.hotbar && !q.um) { q.um = true; q.ex = kNurInventar; q.extra = 3; return; }  // großes Kreativ-Inventar zeigt nur die Schnellleiste: kurz auf „nur Inventar“ schalten
                else { ende("Could not find your items", "Felder nicht gefunden"); return; }
            }
            ++q.nr;
    }
}

// ---------- Quick Leave: Welt oder Server sofort verlassen ----------
// Geht denselben Weg wie von Hand: Escape-Menü auf, „Save & Quit“ drücken. Dafür hat das Pack unten links im Escape-Menü
// einen zweiten, unsichtbaren Knopf dafür (basalt_raus). Geklickt wird erst, wenn seine Farbe unter dem Zeiger zu sehen ist
struct Raus { bool an = false; int schritt = 0, y = 0; ULONGLONG zeit = 0, ende = 0; } g_raus;
constexpr ULONGLONG kRausDoppelt = 500, kRausFrist = 4000;  // ms zwischen den beiden Drücken, ms bis zum Aufgeben
void rausEnde(const char* text, const char* warum) {
    if (g_raus.schritt == 3) eingabe::druecken(false);
    g_raus = {};
    if (text) melde("Quick Leave", text, &atlas::raus_klein);
    dateien::log(dateien::datenOrdner(), std::string("Schnell verlassen: ") + warum);
}
void rausTaste() {
    static ULONGLONG zuletzt = 0;
    const ULONGLONG jetzt = GetTickCount64(), davor = std::exchange(zuletzt, jetzt);
    if (g_raus.an || jetzt - davor > kRausDoppelt) return;
    zuletzt = 0;
    if (packs::stand() != packs::Stand::An) { melde("Quick Leave", "Needs Basalt UI", &atlas::raus_klein); return; }
    g_raus = {true, 0, 0, jetzt, jetzt + kRausFrist};
}
void raus(float h, int knopf) {  // jedes Bild
    auto& q = g_raus;
    if (!q.an) return;
    const ULONGLONG jetzt = GetTickCount64();
    if (!eingabe::vorn()) { rausEnde(nullptr, "Fenster gewechselt"); return; }
    if (q.schritt == 2 && knopf == 3) { eingabe::zeigerAuf(4, q.y); eingabe::druecken(true); q.schritt = 3; q.zeit = jetzt + 40; return; }
    if (jetzt < q.zeit) return;
    if (q.schritt == 3) { rausEnde(nullptr, "verlassen"); return; }
    if (jetzt > q.ende) { rausEnde("Could not leave, use the pause menu", "Knopf nicht gefunden"); return; }
    if (q.schritt == 0) { eingabe::escape(); q.schritt = 1; q.zeit = jetzt + 150; }
    else if (eingabe::steuert()) { if (q.schritt == 2) rausEnde(nullptr, "Menü wieder zu"); }
    else if (q.schritt == 1) { q.y = static_cast<int>(h) - 4; eingabe::zeigerAuf(4, q.y); q.schritt = 2; q.zeit = jetzt + 100; }
    else { eingabe::zeigerAuf(4, q.y); overlay::knopfFragen(4, q.y); q.zeit = jetzt + 200; }
}

// ---------- Mod-Menü ----------
void karte(Leinwand& l, Rechteck r, const Bild& b, const std::string& name, const std::string& text, Zustand z, int nr) {
    const bool schalter = nr >= kSicher, mitMehr = !schalter || nr == kHandel;  // Schalter haben keine eigenen Einstellungen, außer Trade Preview
    const bool an = z == Zustand::An, u = ueber(r);
    const float t = weich(gleite(lauf(name, 2), an)), tu = gleite(lauf(name, 3), u, kZeit * .6f);
    l.platte(r, misch(kKarteAus, akz(kKarteAn), t), false, t < .5f, ecken());  // an = erhaben, aus = eingedrückt
    if (t > 0 && t < 1) l.flaeche({r.x + 2, r.y + 2, (r.b - 4) * (an ? t : 1 - t), r.h - 4}, grau(1, .14f * (1 - std::abs(2 * t - 1))));  // Lichtstreifen beim Umschalten
    if (tu > 0) l.flaeche(r, {}, grau(1, tu), kRahmen, ecken());
    const Farbe f = mitDeck(kText, std::lerp(kInhaltAus, 1.f, t));
    if (z == Zustand::Defekt) l.flaeche({r.x + r.b - 24, r.y + 10, 12, 12}, kDefekt);
    l.symbol(b, r.x + 16, r.y + 30, 1, f);
    l.text(name, r.x + 80, r.y + 41, true, 2, f);
    absatz(l, text, r.x + 80, r.y + 66, 286, 2, f);
    const Rechteck mehr{r.x + r.b - 46, r.y + 36, 34, 40};
    if (mitMehr && ueber(mehr)) l.flaeche(mehr, akz(.4f));
    if (mitMehr) for (float i = 0; i < 3; ++i) l.flaeche({mehr.x + 7 + i * 8, mehr.y + 18, 4, 4}, f);
    if (nr == kHandel && (klick(mehr) || rechts(r))) oeffne(nr);
    else if (schalter) {
        if (!klick(r) && !rechts(r)) return;
        if (nr == kJava) javaUi();
        else if (nr == kSpielen && g_spielen && !defektGrund("playscreen").empty()) spielenNeu();
        else if (nr == kSpielen) nachNeustart(g_spielen, "Play Screen", atlas::palette_klein);
        else if (nr == kWerbung) nachNeustart(g_ohneWerbung, "Hide Ads", atlas::schild_klein);
        else if (nr == kUpdate) updatePruefung();
        else if (nr >= kFeuer && g_javaUi != packs::Stand::An) melde(name, "Needs Basalt UI", &atlas::java_klein);
        else if ((nr == kWasser || nr == kLava) && g_serverSicher) melde(name, "Blocked by Server Safe", &atlas::schild_klein);
        else if (nr == kWasser) nachNeustart(g_aus.wasser, "Clear Water", atlas::tropfen_klein);
        else if (nr == kLava) nachNeustart(g_aus.lava, "Clear Lava", atlas::lava_klein);
        else if (nr == kFeuer) nachNeustart(g_aus.feuer, "Low Fire", atlas::flamme_klein);
        else if (nr == kSchild) nachNeustart(g_aus.schild, "Low Shield", atlas::abwehr_klein);
        else if (nr == kHandel) nachNeustart(g_aus.handel, "Trade Preview", atlas::handel_klein);
        else if (nr == kBeine) nachNeustart(g_aus.beine, "Jump Legs Fix", atlas::rennen_klein);
        else if (nr == kEimer) nachNeustart(g_aus.eimer, "Trash Slot", atlas::eimer_klein);
        else serverSicher();
    }
    else if (nr == kBesatz && z == Zustand::Defekt) { if (klick(r) || rechts(r)) g_v->neuVersuchen("trims", kopie()); }
    else if (klick(mehr) || rechts(r)) oeffne(nr);
    else if (klick(r)) { if (nr < kAussehen) schalte(g_module[nr]); else oeffne(nr); }
}
std::string klein(std::string s) {
    for (auto& c : s) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return s;
}

float karten(Leinwand& l, float x, float y) {
    int n = 0;
    const std::string s = klein(g_suche);
    auto eine = [&](const Bild& b, const char* name, const std::string& text, Zustand z, int nr) {
        if (!s.empty() && klein(name).find(s) == std::string::npos && klein(text).find(s) == std::string::npos) return;
        const Rechteck r{x + static_cast<float>(n % 2) * (kKarteB + kAbstand), y + static_cast<float>(n / 2) * (kKarteH + kAbstand), kKarteB, kKarteH};
        ++n;
        karte(l, r, b, name, text, z, nr);
    };
    const Seite seite = g_seite;
    if ((seite != Seite::Client && seite != Seite::Packs) || !s.empty())
        for (int i = 0; i < kAnzahl; ++i) if (i != kTausch && (seite != Seite::Hud || g_module[i].hud || i == kKreuz || (i >= kWege && i <= kKaesten) || !s.empty())) {  // Locked Trades steht bei Trade Preview
            const std::string g = defektGrund(g_module[i].id);
            eine(g_module[i].gross, g_module[i].name, !g.empty() ? "Click to try again: " + g : g_module[i].text, zustand(g_module[i]), i);
        }
    if (seite == Seite::Client || !s.empty()) {
        eine(atlas::palette, "Appearance", "Themes, colors, animations and sounds", Zustand::An, kAussehen);
        eine(atlas::keys, "Menu Key", "Opens and closes the menu", Zustand::An, kMenueTaste);
        eine(atlas::schild, "Server Safe", "Turns off modules that servers may forbid", g_serverSicher ? Zustand::An : Zustand::Aus, kSicher);
        eine(atlas::java, "Basalt UI", g_javaUi == packs::Stand::Fehlt ? "The resource pack is not installed" : "Basalt menus and chat, applies after a restart", g_javaUi == packs::Stand::An ? Zustand::An : Zustand::Aus, kJava);
        const std::string g = defektGrund("playscreen");
        eine(atlas::mods, "Play Screen", g_spielen && !g.empty() ? "Click to try again: " + g : "Gray worlds and servers menu, after a restart", !g_spielen ? Zustand::Aus : g.empty() ? Zustand::An : Zustand::Defekt, kSpielen);
        eine(atlas::hud, "Hide Ads", !g_spielen || !g.empty() ? "Only works with Play Screen" : "Folds featured servers away, hides Realms offers", g_ohneWerbung && g_spielen && g.empty() ? Zustand::An : Zustand::Aus, kWerbung);
    }
    if (seite == Seite::Client || !s.empty()) {
        const std::string g = defektGrund("update");
        eine(atlas::laden, "Update Check", g.empty() ? "Looks for new versions on GitHub at start" : "Click to try again: " + g, g_v->zustand("update"), kUpdate);
        const std::string d = defektGrund("trims");
        eine(atlas::besatz, "Armor Trims", d.empty() ? "Try out armor with every trim in 3D" : "Click to try again: " + d, d.empty() ? Zustand::An : Zustand::Defekt, kBesatz);
    }
    if (seite == Seite::Packs || !s.empty()) {  // alles, was als Dateien im Pack liegt
        const bool pack = g_javaUi == packs::Stand::An;
        eine(atlas::flamme, "Low Fire", pack ? "Less fire on screen, applies after a restart" : "Only works with Basalt UI", pack && g_aus.feuer ? Zustand::An : Zustand::Aus, kFeuer);
        eine(atlas::abwehr, "Low Shield", pack ? "Lower off hand shield, applies after a restart" : "Only works with Basalt UI", pack && g_aus.schild ? Zustand::An : Zustand::Aus, kSchild);
        const char* klar = !pack ? "Only works with Basalt UI" : g_serverSicher ? "Blocked by Server Safe" : nullptr;
        eine(atlas::tropfen, "Clear Water", klar ? klar : "See far under water, applies after a restart", !klar && g_aus.wasser ? Zustand::An : Zustand::Aus, kWasser);
        eine(atlas::lava, "Clear Lava", klar ? klar : "See while in lava, applies after a restart", !klar && g_aus.lava ? Zustand::An : Zustand::Aus, kLava);
        eine(atlas::handel, "Trade Preview", pack ? "See locked villager trades early, after a restart" : "Only works with Basalt UI", pack && g_aus.handel ? Zustand::An : Zustand::Aus, kHandel);
        eine(atlas::eimer, "Trash Slot", pack ? "Delete items in creative, applies after a restart" : "Only works with Basalt UI", pack && g_aus.eimer ? Zustand::An : Zustand::Aus, kEimer);
        eine(atlas::rennen, "Jump Legs Fix", pack ? "Your legs keep moving while sprint jumping, after a restart" : "Only works with Basalt UI", pack && g_aus.beine ? Zustand::An : Zustand::Aus, kBeine);
    }
    if (!n) l.text("Nothing found", x + 12, y + 24, false, 2, kNeben);
    return static_cast<float>((n + 1) / 2) * (kKarteH + kAbstand);
}

std::string kuerzen(std::string t, size_t n) {
    if (t.size() <= n) return t;
    while (n && (static_cast<unsigned char>(t[n]) & 0xC0) == 0x80) --n;  // keinen Umlaut zerschneiden
    t.resize(n);
    return t;
}
// ---------- Farbrad ----------
struct Hsv { float h = 0, s = 0, v = 1; };  // alles 0 bis 1
unsigned ausHsv(const Hsv& f) {
    unsigned r = 0;
    for (float d : {1.f, 2.f / 3, 1.f / 3}) {
        const float k = std::clamp(std::abs((f.h + d - std::floor(f.h + d)) * 6 - 3) - 1, 0.f, 1.f);
        r = r << 8 | static_cast<unsigned>(std::lround(std::lerp(1.f, k, f.s) * f.v * 255));
    }
    return r;
}
Hsv zuHsv(unsigned f, float altH) {  // Grau hat keinen Farbton, dann bleibt der alte
    const float r = static_cast<float>(f >> 16 & 255) / 255, g = static_cast<float>(f >> 8 & 255) / 255, b = static_cast<float>(f & 255) / 255;
    const float v = std::max({r, g, b}), c = v - std::min({r, g, b});
    if (c <= 0) return {altH, 0, v};
    const float h = (v == r ? (g - b) / c : v == g ? 2 + (b - r) / c : 4 + (r - g) / c) / 6;
    return {h - std::floor(h), c / v, v};
}
constexpr float kRadFeldH = 196;
bool g_radNeu = false;  // gerade aufgeklappt: einmal hinrollen, falls es unten abgeschnitten wäre
void radZeigen(const Rechteck& r) {
    if (g_radNeu && g_hatFeld) g_roll += std::max(0.f, r.y + r.h + 10 - g_feld.y - g_feld.h);
    g_radNeu = false;
}
// Rad für Farbton und Sättigung, daneben die Helligkeit, rechts die Farbe selbst und fertige Farben. true = geändert
bool farbFeld(Leinwand& l, const std::string& nr, Rechteck r, unsigned& wert, const std::vector<unsigned>& fertige = {}) {
    struct Merk { Hsv f; unsigned zuletzt = ~0u; };
    static std::map<std::string, Merk> alle;  // sonst ginge bei Schwarz und Grau der Farbton verloren
    static std::string zieht;
    static int teil = 0;
    auto& q = alle[nr];
    if (q.zuletzt != wert) { q.f = zuHsv(wert, q.f.h); q.zuletzt = wert; }
    const float d = 172, halb = d / 2;
    const Rechteck rad{r.x + 12, r.y + 12, d, d}, hell{rad.x + d + 18, r.y + 12, 28, d};
    const float mx = rad.x + halb, my = rad.y + halb, rx = hell.x + hell.b + 22;
    bool neu = false;
    l.platte(r, kGrube, false, true);
    if (std::hypot(m.x - mx, m.y - my) <= halb && klick(rad)) { zieht = nr; teil = 1; if (q.f.v < .25f) q.f.v = 1; }  // sonst bliebe Schwarz schwarz
    if (klick(hell)) { zieht = nr; teil = 2; }
    if (zieht == nr) {
        if (teil == 1) { q.f.h = std::atan2(m.y - my, m.x - mx) / 6.2831853f; q.f.h -= std::floor(q.f.h); q.f.s = std::min(1.f, std::hypot(m.x - mx, m.y - my) / (halb - 4)); }
        else q.f.v = std::clamp(1 - (m.y - hell.y - 4) / (d - 8), 0.f, 1.f);
        if (const unsigned f = ausHsv(q.f); f != wert) { wert = q.zuletzt = f; neu = true; }
        if (!m.links) zieht.clear();
    }
    l.farbrad(rad, std::max(.35f, q.f.v), grau(0, 1), 2);
    const float a = q.f.h * 6.2831853f, kx = std::round(mx + std::cos(a) * q.f.s * (halb - 4)), ky = std::round(my + std::sin(a) * q.f.s * (halb - 4));
    l.flaeche({kx - 9, ky - 9, 18, 18}, grau(0, .8f), {}, 0, 9);
    l.flaeche({kx - 7, ky - 7, 14, 14}, hex(wert), kWeiss, 2, 7);
    l.flaeche(hell, grau(0, 1));
    constexpr int kStreifen = 42;
    for (int i = 0; i < kStreifen; ++i) l.flaeche({hell.x + 2, hell.y + 2 + static_cast<float>(i) * 4, hell.b - 4, 4}, hex(ausHsv({q.f.h, q.f.s, 1 - static_cast<float>(i) / (kStreifen - 1)})));
    l.flaeche({hell.x - 3, std::round(hell.y + 4 + (1 - q.f.v) * (d - 8)) - 4, hell.b + 6, 8}, hex(wert), kWeiss, 2);
    l.flaeche({rx, r.y + 12, 96, 44}, hex(wert), grau(0, .8f), 2);
    char name[8];
    std::snprintf(name, sizeof name, "#%06X", wert & 0xFFFFFF);
    l.text(name, rx + 110, r.y + 40, false, 2, kText);
    for (size_t i = 0; i < fertige.size(); ++i) {
        const Rechteck k{rx + static_cast<float>(i % 5) * 32, r.y + 72 + static_cast<float>(i / 5) * 32, 24, 24};
        if (klick(k)) { wert = fertige[i]; neu = true; }
        l.flaeche(k, hex(fertige[i]), fertige[i] == wert ? kWeiss : ueber(k) ? grau(1, .8f) : grau(0, .5f), fertige[i] == wert ? 3.f : 2.f);
    }
    return neu;
}

// Schalter mit Schieber, t = 0 aus bis 1 an
void schalter(Leinwand& l, Rechteck k, float t, bool u) {
    l.platte(k, misch(kGrube, akz(kKnopfHover), t), u, true);
    l.platte({std::round(k.x + 2 + t * (k.b - 24)), k.y + 2, 20, k.h - 4}, misch(grau(.55f, 1), kWeiss, t), false);
}
// Standardwert zu einer Einstellung: gleiche Stelle in einer frischen Fassung derselben Werte. nullptr = keiner bekannt
const void* standardVon(const void* p) {
    const void* aus = nullptr;
    auto in = [&](const auto& hier, const auto& neu) {
        const auto *a = reinterpret_cast<const char*>(&hier), *q = static_cast<const char*>(p);
        if (!aus && std::less_equal<>{}(a, q) && std::less<>{}(q, a + sizeof hier)) aus = reinterpret_cast<const char*>(&neu) + (q - a);
    };
    auto alle = [&](const auto&... hier) { ([&] { static const std::remove_cvref_t<decltype(hier)> neu{}; in(hier, neu); }(), ...); };
    if (p == &g_aus.taste) return nullptr;  // die Menütaste hat ihren eigenen Weg
    static unsigned akzent;
    if (p == &g_aus.farbe) { akzent = kThemen[g_aus.thema].akzent; return &akzent; }
    alle(g_zoom, g_ortWerte, g_effektWerte, g_uhr, g_kreuz, g_ruestung, g_zaehler, g_wege, g_karte, g_frei, g_f3, g_liste, g_namen, g_leben, g_info, g_umriss, g_chunks, g_kaesten, g_essen, g_weltWerte, g_flug, g_chat, g_aus);
    static const int hundert = 100, notiz = 'N', raus = VK_END, rechner = 'K', keine = 0;
    static const bool ja = true;
    in(g_hellStaerke, hundert); in(g_shulkerGroesse, hundert); in(g_notizTaste, notiz); in(g_rausTaste, raus); in(g_rechnerTaste, rechner); in(g_umschalterZeigen, ja);
    for (const auto& u : g_umschalter) in(u.wahl, u.standard);
    static Stil stil;
    for (const auto& q : g_module) { in(q.taste, keine); if (const void* davor = aus; !davor) { in(q.s, stil); if (aus) stil = q.standard(); } }
    return aus;
}
// Kreispfeil: zurück auf den Standard
void zurueckPfeil(Leinwand& l, const Rechteck& k, Farbe f) {
    const float mx = k.x + k.b / 2, my = k.y + k.h / 2, r = 6.5f;
    auto px = [&](float w) { return mx + r * std::cos(w); };
    auto py = [&](float w) { return my + r * std::sin(w); };
    constexpr int n = 10;
    constexpr float von = -2.2f, weit = 4.9f;  // links oben beginnen, im Uhrzeigersinn
    for (int i = 0; i < n; ++i) { const float a = von + weit * static_cast<float>(i) / n, e = von + weit * static_cast<float>(i + 1) / n; l.linie(px(a), py(a), px(e), py(e), 2, f, true); }
    const float sx = px(von), sy = py(von);
    l.linie(sx, sy, sx, sy - 5, 2, f, true);
    l.linie(sx, sy, sx + 5, sy + .5f, 2, f, true);
}
std::unordered_map<std::string, bool> g_gruppeAnders;  // steht in der aufgeklappten Gruppe etwas nicht auf dem Standard?
struct Zeilen {
    Leinwand& l;
    float x, y, b;
    bool geaendert = false, alles = false, anders = false;  // alles = Gruppe ganz zurücksetzen, anders = eine Zeile steht nicht auf dem Standard
    std::string pfad{};  // offene Gruppe, damit gleichnamige Zeilen verschiedener Gruppen sich nicht vermischen

    bool pfeil(const Rechteck& k) {
        if (ueber(k)) l.platte(k, akz(kKnopfHover), true);
        zurueckPfeil(l, k, ueber(k) ? kWeiss : kNeben);
        return klick(k);
    }
    // Kreispfeil hinter dem Namen, nur solange der Wert nicht der Standard ist. Vor dem Klick auf die Zeile selbst rufen
    template <class T> void zurueck(const Rechteck& r, const char* name, T& wert, const std::type_identity_t<T>* standard) {
        if (!standard || wert == *standard) return;
        if (!alles && !pfeil({r.x + 12 + l.breite(name, true, 2) + 10, r.y + 6, 26, 26})) { anders = true; return; }
        wert = *standard;
        geaendert = true;
    }

    // Überschrift, die beim Anklicken ihre Zeilen ausklappt. an = eigener Schalter rechts
    void gruppe(const char* name, bool* an, const std::function<void()>& inhalt) {
        const std::string nr = std::to_string(g_offen) + "/" + name;
        const Rechteck r{x, y, b, 48}, s{r.x + r.b - 62, r.y + 13, 48, 22};
        y += 48;
        if (an && klick({s.x - 8, r.y, s.b + 16, r.h})) { *an = !*an; geaendert = true; ton(*an ? klang::An : klang::Aus); }
        const bool offen = g_auf.contains(nr), altAlles = alles, altAnders = std::exchange(anders, false);
        const float br = l.breite(name, true, 2);
        const Rechteck pf{x + 12 + br + 36, r.y + 11, 26, 26};
        const bool zeigt = offen && g_gruppeAnders[nr];
        if (zeigt && klick(pf)) alles = true;
        if (klick(r)) { if (offen) g_auf.erase(nr); else g_auf.insert(nr); g_wahl.clear(); }
        const float t = weich(gleite(lauf(nr, 7), g_auf.contains(nr))), hell = an ? std::lerp(kInhaltAus, 1.f, gleite(lauf(nr, 8), *an)) : 1;
        if (ueber(r)) l.flaeche(r, akz(.16f));
        l.text(name, x + 12, r.y + 31, true, 2, mitDeck(kText, hell));
        if (zeigt) pfeil(pf);
        const float px = x + 12 + br + 14, py = r.y + 24;  // Pfeil, dreht sich beim Aufklappen nach unten
        for (float seite : {-1.f, 1.f}) {
            const float w = t * 1.5708f, ax = -3, ay = 7 * seite, bx = 4, by = 0;
            l.linie(px + ax * std::cos(w) - ay * std::sin(w), py + ax * std::sin(w) + ay * std::cos(w), px + bx * std::cos(w) - by * std::sin(w), py + bx * std::sin(w) + by * std::cos(w), 2.5f, mitDeck(kText, hell), true);
        }
        if (an) schalter(l, s, weich(gleite(lauf(nr, 9), *an)), ueber(s));
        if (t <= 0) { alles = altAlles; anders = altAnders; return; }
        const float oben = y, altX = x, altB = b, deck = l.deck;
        const std::string altPfad = std::exchange(pfad, nr + "/");
        const Rechteck feld = g_feld;
        float& hoch = g_gruppeHoch[nr];
        if (t < 1) {  // unterwegs nur so viel zeigen, wie schon offen ist
            g_feld.y = std::max(feld.y, oben); g_feld.h = std::max(0.f, std::min(feld.y + feld.h, oben + hoch * t) - g_feld.y);
            l.schnittSetzen(g_feld); l.deck *= t;
        }
        x += 16; b -= 16;
        inhalt();
        g_gruppeAnders[nr] = anders; anders = anders || altAnders; alles = altAlles;
        l.flaeche({altX + 4, oben + 4, 2, y - oben - 8}, akz(.5f));
        hoch = y + 6 - oben;
        x = altX; b = altB; pfad = altPfad;
        if (t < 1) { g_feld = feld; const float ox = std::exchange(l.ox, 0.f); l.schnittSetzen(feld); l.ox = ox; l.deck = deck; }
        y = oben + hoch * t;
    }
    // Zwischenüberschrift mit Trennstrich, trennt die Abschnitte einer Seite
    void titel(const char* text) {
        y += 14;
        const float br = l.breite(text, true, 2);
        l.flaeche({x, y + 12, 24, 2}, akz(.45f));
        l.text(text, x + 36, y + 20, true, 2, kNeben);
        l.flaeche({x + 48 + br, y + 12, b - 66 - br, 2}, akz(.45f));
        y += 32;
    }
    void fenster(const char* name, int nr) {  // Knopf für das eigene Fenster des Moduls
        if (zustand(g_module[nr]) != Zustand::An) { hinweis("Turn it on to use it"); return; }
        if (knopf(l, name, {x + 12, y, 280, 42})) extraAuf(nr, true);
        y += 54;
    }
    void hinweis(const char* text) { l.text(text, x + 12, y + 24, false, 2, kNeben); y += 34; }
    Rechteck naechste(const char* name) {
        const Rechteck r{x, y, b, 38};
        y += 38;
        if (ueber(r)) l.flaeche(r, akz(.16f));
        l.text(name, x + 12, r.y + 26, true, 2, kText);
        return r;
    }
    void regler(const char* name, int& wert, int von, int bis, int schritt, int standard) {
        const Rechteck r = naechste(name);
        const float re = r.x + r.b - 14;
        const Rechteck zahl{re - 340, r.y + 4, 132, 30}, zurueck{zahl.x + 98, zahl.y, 34, 30}, bahn{re - 192, r.y + 4, 192, 30};
        l.platte({zahl.x, zahl.y, 100, 30}, kGrube, false, true);
        l.platte(zurueck, akz(ueber(zurueck) ? kKnopfHover : kKnopf), ueber(zurueck));
        l.text(std::to_string(wert), zahl.x + 10, zahl.y + 22, false, 2, kText);
        zurueckPfeil(l, zurueck, wert == standard ? mitDeck(kText, .35f) : kText);
        anders = anders || wert != standard;
        if (klick(zurueck) || (alles && wert != standard)) { wert = standard; geaendert = true; }
        l.platte({bahn.x, bahn.y + 8, bahn.b, 14}, kGrube, false, true);
        if (klick(bahn)) g_zieh = &wert;
        if (g_zieh == &wert) {
            const float t = std::clamp((m.x - bahn.x - 7) / (bahn.b - 14), 0.f, 1.f);
            const int neu = std::clamp(static_cast<int>(std::lround((von + t * static_cast<float>(bis - von)) / static_cast<float>(schritt))) * schritt, von, bis);
            if (neu != wert) { wert = neu; geaendert = true; }
            if (!m.links) g_zieh = nullptr;
        }
        const float t = std::clamp(static_cast<float>(wert - von) / static_cast<float>(bis - von), 0.f, 1.f);
        const Rechteck griff{std::round(bahn.x + t * (bahn.b - 14)), bahn.y + 2, 14, 26};
        l.platte(griff, hex(g_aus.farbe), ueber(bahn) || g_zieh == &wert);
    }
    void themen() {
        const float kb = (b - 18 - 3 * 10) / 4;
        for (int i = 0; i < kThemenZahl; ++i) {
            const Rechteck k{x + static_cast<float>(i % 4) * (kb + 10), y + static_cast<float>(i / 4) * 54, kb, 46};
            const bool an = g_aus.thema == i;
            l.platte(k, hex(toenen(0x48494A, kThemen[i])), ueber(k) || an, false, ecken());
            l.flaeche({k.x + 10, k.y + 13, 20, 20}, hex(kThemen[i].akzent), an ? kWeiss : grau(0, .5f), 2.f);
            l.text(kThemen[i].name, k.x + 40, k.y + 30, true, 2, an ? kWeiss : kText);
            if (klick(k) && !an) setzeThema(i);
        }
        y += 2 * 54 + 8;
    }
    void haken(const char* name, bool& wert) {
        const Rechteck r = naechste(name);
        zurueck(r, name, wert, static_cast<const bool*>(standardVon(&wert)));
        if (klick(r)) { wert = !wert; geaendert = true; ton(wert ? klang::An : klang::Aus); }
        schalter(l, {r.x + r.b - 62, r.y + 8, 48, 22}, weich(gleite(lauf(pfad + name, 4 + g_offen * 16), wert)), ueber(r));
    }
    // Auswahl aus einer Liste, klappt unter der Zeile auf
    void liste(const char* name, int& wert, const std::vector<const char*>& auswahl, int standard = -1) {
        const Rechteck r = naechste(name), k{r.x + r.b - 294, r.y + 2, 280, 34};
        const std::string nr = pfad + name;
        const bool auf = g_wahl == nr;
        zurueck(r, name, wert, standard >= 0 ? &standard : static_cast<const int*>(standardVon(&wert)));
        l.platte(k, akz(auf || ueber(k) ? kKnopfHover : kKnopf), ueber(k) || auf);
        l.text(auswahl[static_cast<size_t>(wert)], k.x + 12, k.y + 24, false, 2, kText);
        for (float i = 0; i < 4; ++i) l.flaeche({k.x + k.b - 28 + i * 2, k.y + 13 + (auf ? 3 - i : i) * 2, 14 - i * 4, 2}, kText);
        if (klick(k)) g_wahl = auf ? "" : nr;
        if (!auf) return;
        for (size_t i = 0; i < auswahl.size(); ++i) {
            const Rechteck z{k.x, y, k.b, 32};
            y += 32;
            l.flaeche(z, static_cast<int>(i) == wert ? akz(kKnopf) : ueber(z) ? akz(kKarteAn) : kGrube);
            l.text(auswahl[i], z.x + 12, z.y + 23, false, 2, static_cast<int>(i) == wert || ueber(z) ? kWeiss : kText);
            if (klick(z)) { wert = static_cast<int>(i); g_wahl.clear(); geaendert = true; }
        }
        y += 6;
    }
    void liste(const char* name, bool& wert, const char* ja, const char* nein) {
        int i = !wert;
        const auto* s = static_cast<const bool*>(standardVon(&wert));
        liste(name, i, {ja, nein}, s ? !*s : -1);
        wert = !i;
    }
    void taste(const char* name, int& wert, bool darfLeer) {
        const Rechteck r = naechste(name), k{r.x + r.b - 254, r.y + 2, 240, 34}, weg{k.x + k.b - 36, k.y, 36, 34};
        const bool wartet = g_taste == &wert;
        if (!wartet) zurueck(r, name, wert, static_cast<const int*>(standardVon(&wert)));
        l.platte(k, akz(wartet || ueber(k) ? kKnopfHover : kKnopf), ueber(k) || wartet);
        mitte(l, wartet ? "Press a key..." : tastenName(wert), {k.x, k.y, k.b - (darfLeer ? 36 : 0), k.h}, false, 2, wert || wartet ? kText : kNeben);
        if (darfLeer) {
            l.platte(weg, akz(ueber(weg) ? kKnopfHover : kStartKnopf), ueber(weg));
            mitte(l, "X", weg, true, 1, kText);
            if (klick(weg)) { wert = 0; g_taste = nullptr; geaendert = true; }
        }
        if (klick(k)) g_taste = wartet ? nullptr : &wert;
    }
    // Fertige Formen, darunter links das Raster zum Malen und rechts die Vorschau in echter Größe
    void kreuz() {
        const bool echt = !g_kreuz.art;
        auto vorschau = [&](const Rechteck& hell, const Rechteck& dunkel) {
            l.flaeche(hell, hex(0x9DB7D6));
            l.flaeche(dunkel, hex(0x1B1D1B));
            const bool trifft = g_kreuz.treffer && GetTickCount64() / 1200 & 1, durch = trifft ? g_kreuz.art < 2 && g_kreuz.trefferDurch : g_kreuz.art < 2;  // zeigt beide Farben im Wechsel
            const Farbe c = hex(trifft ? g_kreuz.trefferFarbe : echt ? 0xFFFFFF : g_kreuz.farbe, echt ? 1 : g_kreuz.deckkraft / 100.f);
            for (auto& [v, hinter] : {std::pair{hell, hex(0x9DB7D6)}, std::pair{dunkel, hex(0x1B1D1B)}})
                kreuzMalen(l, echt ? kFormen[0] : g_kreuz.form, v.x + v.b / 2, v.y + v.h / 2, echt ? 4.f : static_cast<float>(g_kreuz.groesse), durch ? durchFarbe(c, hinter) : c, !echt && g_kreuz.rand && !durch);
        };
        if (echt) {
            const float vb = (b - 18) / 2;
            vorschau({x, y, vb, 100}, {x + vb, y, vb, 100});
            y += 112;
            return;
        }
        const float kb = (b - 18 - 7 * 10) / 8;
        for (int i = 0; i < 8; ++i) {
            const Rechteck k{x + static_cast<float>(i) * (kb + 10), y, kb, 62};
            const bool an = g_kreuz.form == kFormen[i];
            l.platte(k, an ? akz(kKarteAn) : kKarteAus, ueber(k) || an, !an, ecken());
            kreuzMalen(l, kFormen[i], k.x + k.b / 2, k.y + k.h / 2, 3, kWeiss, false);
            if (klick(k)) { g_kreuz.form = kFormen[i]; geaendert = true; }
        }
        y += 76;
        constexpr float z = 20;
        const Rechteck feld{x, y, kPunkte * z + 4, kPunkte * z + 4};
        l.platte(feld, kGrube, false, true);
        if (!m.links) { geaendert |= g_malt != 0; g_malt = 0; }
        for (int r = 0; r < kPunkte; ++r) for (int s = 0; s < kPunkte; ++s) {
            const Rechteck k{feld.x + 2 + static_cast<float>(s) * z, feld.y + 2 + static_cast<float>(r) * z, z, z};
            auto& reihe = g_kreuz.form[static_cast<size_t>(r)];
            const auto punkt = static_cast<unsigned short>(1 << s);
            if (klick(k)) g_malt = reihe & punkt ? 2 : 1;
            if (g_malt && ueber(k)) reihe = static_cast<unsigned short>(g_malt == 1 ? reihe | punkt : reihe & ~punkt);
            const bool an = reihe & punkt;
            l.flaeche({k.x + 1, k.y + 1, z - 2, z - 2}, an ? hex(g_kreuz.farbe) : grau(1, r == kMitte || s == kMitte ? .13f : .06f), ueber(k) ? kWeiss : Farbe{}, ueber(k) ? 2.f : 0.f);
        }
        const float vx = feld.x + feld.b + 20, vb = x + b - 18 - vx;
        vorschau({vx, y, vb / 2, 200}, {vx + vb / 2, y, vb / 2, 200});
        l.text("Draw with the left mouse button", vx, y + 226, false, 2, kText);
        l.text("Click a dot again to remove it", vx, y + 246, false, 2, kNeben);
        if (knopf(l, "Clear", {vx, y + 262, 130, 40})) { g_kreuz.form = {}; geaendert = true; }
        y += feld.h + 12;
    }
    // Feste Farben zum Anklicken, der Knopf daneben klappt das Farbrad für jede andere auf
    void farbe(const char* name, unsigned& wert, const std::vector<unsigned>& auswahl) {
        const Rechteck r = naechste(name);
        const Rechteck knopf{r.x + r.b - 78, r.y + 2, 64, 34};
        zurueck(r, name, wert, static_cast<const unsigned*>(standardVon(&wert)));
        const std::string nr = pfad + name;
        const bool auf = g_wahl == nr;
        l.platte(knopf, akz(auf || ueber(knopf) ? kKnopfHover : kKnopf), ueber(knopf) || auf);
        l.flaeche({knopf.x + 8, knopf.y + 7, 20, 20}, hex(wert), grau(0, .6f), 2);
        for (float i = 0; i < 4; ++i) l.flaeche({knopf.x + 38 + i * 2, knopf.y + 13 + (auf ? 3 - i : i) * 2, 14 - i * 4, 2}, kText);
        if (klick(knopf)) { g_wahl = auf ? "" : nr; g_radNeu = !auf; }
        float px = knopf.x - 10 - static_cast<float>(auswahl.size()) * 30 + 6;
        for (unsigned f : auswahl) {
            const Rechteck k{px, r.y + 7, 24, 24};
            px += 30;
            if (klick(k)) { wert = f; geaendert = true; }
            l.flaeche(k, hex(f), f == wert ? kWeiss : ueber(k) ? grau(1, .8f) : grau(0, .5f), f == wert ? 3.f : 2.f);
        }
        if (!auf) return;
        const Rechteck feld{x + b - 14 - 460, y + 2, 460, kRadFeldH};
        radZeigen(feld);
        geaendert |= farbFeld(l, nr, feld, wert);
        y += kRadFeldH + 10;
    }
};

// Zeile eines Waypoints: Farbe, Name, Dimension und Ort (Klick = ändern), sichtbar, löschen
struct PunktKlick { int name = -1, ort = -1, weg = -1; };
void punktZeile(Leinwand& l, Rechteck r, int i, PunktKlick& k) {
    static const char* const kDimension[]{"Overworld", "Nether", "End"};
    auto& q = g_punkte[static_cast<size_t>(i)];
    const bool name = g_punktName == i && !g_punktOrt, ort = g_punktName == i && g_punktOrt;
    l.platte(r, q.an ? akz(kKarteAn) : kKarteAus, ueber(r), !q.an, ecken());
    const Rechteck farbe{r.x + 12, r.y + 12, 30, 30}, nr{r.x + 54, r.y + 8, 250, 38}, dr{r.x + 314, r.y + 5, 110, 19}, orr{r.x + 314, r.y + 25, 212, 24}, sicht{r.x + r.b - 250, r.y + 9, 110, 36}, loeschen{r.x + r.b - 130, r.y + 9, 118, 36};
    l.flaeche(farbe, hex(q.farbe), ueber(farbe) ? kWeiss : grau(0, .6f), 2);
    const Farbe f = mitDeck(kText, q.an ? 1 : kInhaltAus);
    auto feld = [&](const Rechteck& z, bool schreibt, const std::string& fertig, bool dick, float gross, Farbe ton) {
        if (schreibt || ueber(z)) l.platte(z, kGrube, true, true);
        const std::string& wort = schreibt ? g_nameNeu : fertig;
        if (schreibt && g_nameGanz) l.flaeche({z.x + 7, z.y + z.h / 2 - 5 * gross - 1, l.breite(wort, dick, gross) + 2, 11 * gross}, akz(.9f));
        l.text(schreibt && !g_nameGanz && GetTickCount64() / 500 % 2 ? wort + "_" : wort, z.x + 8, z.y + z.h / 2 + 3 * gross, dick, gross, ton);
    };
    feld(nr, name, q.name, false, 2, f);
    feld(dr, false, kDimension[q.dimension], true, 1, f);
    const std::string stelle = punktOrtText(q);
    feld(orr, ort, stelle, false, l.breite(ort ? g_nameNeu + "_" : stelle, false, 2) > orr.b - 12 ? 1.f : 2.f, ort ? kText : mitDeck(kNeben, f.a));
    if (klick(farbe)) { g_punktFarbe = g_punktFarbe == i ? -1 : i; g_radNeu = g_punktFarbe == i; }
    if (klick(dr)) { q.dimension = (q.dimension + 1) % 3; wegeSpeichern(); }
    if (klick(nr)) { if (name) g_nameGanz = false; else k.name = i; }
    if (klick(orr)) { if (ort) g_nameGanz = false; else k.ort = i; }
    if (knopf(l, q.an ? "Hide" : "Show", sicht)) { q.an = !q.an; wegeSpeichern(); }
    if (knopf(l, gefragt(300 + i) ? "Sure?" : "Delete", loeschen) && sicher(300 + i)) k.weg = i;
}
void punktFarbFeld(Leinwand& l, Rechteck r, int i) {
    static bool offen = false;
    if (farbFeld(l, "punkt " + std::to_string(i), r, g_punkte[static_cast<size_t>(i)].farbe, {std::begin(kPunktFarben), std::end(kPunktFarben)})) offen = true;
    if (offen && !m.links) { offen = false; wegeSpeichern(); }  // beim Ziehen nicht in jedem Bild speichern
}
// Erst nach dem Zeichnen, denn dabei kann ein Punkt verschwinden
void punktAusfuehren(const PunktKlick& k) {
    if (k.name >= 0) { if (const int i = punktFertigUnd(k.name); i >= 0) punktUmbenennen(i); }
    if (k.ort >= 0) { if (const int i = punktFertigUnd(k.ort); i >= 0) punktOrtTippen(i, false); }
    if (k.weg >= 0) if (const int i = punktFertigUnd(k.weg); i >= 0) { g_punktFarbe = -1; g_punkte.erase(g_punkte.begin() + i); wegeSpeichern(); }
}
// Liste der Waypoints dieser Welt
float wegeListe(Leinwand& l, float x, float y, float b) {
    const float von = y;
    static bool zeigen = false;  // die neue Zeile ganz ins Bild rollen, man tippt gleich darin
    const auto neu = [&] { zeigen = true; return y + 66 + static_cast<float>(g_punkte.size()) * 60 - von; };
    if (knopf(l, "Add Waypoint Here", {x, y, 280, 42})) { punktNameFertig(true); if (punktHinzu()) { punktUmbenennen(0); return neu(); } }
    if (knopf(l, "Add at Coordinates", {x + 292, y, 290, 42})) { punktNameFertig(true); if (punktHinzu(nullptr, true)) { punktOrtTippen(0, true); return neu(); } }
    y += 56;
    const std::string wo = !g_wegDa ? "Join a world to see its waypoints" : g_punkte.empty() ? "No waypoints in this world yet" : "World: " + kuerzen(g_wegWelt.empty() ? std::string("unnamed") : g_wegWelt, 44);
    l.text(wo, x + 2, y + 12, false, 2, kNeben);
    y += 28;
    PunktKlick k;
    for (int i = 0; i < static_cast<int>(g_punkte.size()); ++i, y += 60) {
        const Rechteck r{x, y, b - 18, 54}, rad{x, y + 58, 460, kRadFeldH};
        const bool offen = g_punktFarbe == i;
        if (offen) y += kRadFeldH + 8;
        if (!i && g_hatFeld && std::exchange(zeigen, false)) g_roll += std::max(0.f, r.y + r.h + 10 - g_feld.y - g_feld.h);
        const auto da = [](const Rechteck& q) { return !g_hatFeld || (q.y <= g_feld.y + g_feld.h && q.y + q.h >= g_feld.y); };
        if (da(r)) punktZeile(l, r, i, k);
        if (offen) radZeigen(rad);
        if (offen && da(rad)) punktFarbFeld(l, rad, i);
    }
    if (m.klick && ueber({x, von, b, y - von})) punktNameFertig(true);  // Klick daneben übernimmt, was getippt ist
    punktAusfuehren(k);
    return y - von + 10;
}

// ---------- Notizen schreiben ----------
float notizenListe(Leinwand& l, float x, float y, float b) {
    const float von = y;
    if (knopf(l, "New Note", {x, y, 200, 42}) && g_notizen.size() < 100) { notizFertig(); g_notizen.insert(g_notizen.begin(), Notiz{}); g_notiz = 0; g_schreib = 0; return 56; }
    l.text(g_notizen.empty() ? "Nothing written down yet" : "Click a note to change it, Esc when you are done", x + 218, y + 28, false, 2, kNeben);
    y += 56;
    int weg = -1, neu = -1;
    size_t stelle = 0;
    for (int i = 0; i < static_cast<int>(g_notizen.size()); ++i) {
        auto& n = g_notizen[static_cast<size_t>(i)];
        const bool schreibt = g_notiz == i;
        const float tb = b - 18 - 150;
        const auto z = notizZeilen(l, n.text, tb - 24);
        const Rechteck r{x, y, b - 18, std::max(96.f, 20 * static_cast<float>(z.size()) + 24)}, feld{r.x + 8, r.y + 8, tb - 8, r.h - 16};
        y += r.h + 8;
        if (g_hatFeld && (r.y > g_feld.y + g_feld.h || r.y + r.h < g_feld.y)) continue;
        l.platte(r, n.fest ? akz(kKarteAn) : kKarteAus, ueber(r), !n.fest, ecken());
        if (schreibt || ueber(feld)) l.platte(feld, kGrube, schreibt, true);
        if (schreibt && GetTickCount64() / 500 % 2 == 0) for (size_t k = 0; k < z.size(); ++k) if (g_schreib >= z[k].first && (k + 1 == z.size() || g_schreib < z[k + 1].first)) {
            l.flaeche({feld.x + 8 + l.breite(n.text.substr(z[k].first, g_schreib - z[k].first), false, 2), feld.y + 5 + 20 * static_cast<float>(k), 2, 18}, kWeiss);
            break;
        }
        for (size_t k = 0; k < z.size(); ++k) l.text(n.text.substr(z[k].first, z[k].second - z[k].first), feld.x + 8, feld.y + 20 + 20 * static_cast<float>(k), false, 2, kText);
        if (klick(feld)) {  // der Strich kommt dorthin, wo man hinklickt
            neu = i;
            const auto [a, e] = z[static_cast<size_t>(std::clamp((m.y - feld.y - 5) / 20, 0.f, static_cast<float>(z.size() - 1)))];
            stelle = a;
            for (float w = 0; stelle < e;) {
                size_t k = 1;
                while (stelle + k < e && (n.text[stelle + k] & 0xC0) == 0x80) ++k;
                const float zb = l.breite(n.text.substr(stelle, k), false, 2);
                if (feld.x + 8 + w + zb / 2 > m.x) break;
                w += zb; stelle += k;
            }
        }
        if (knopf(l, n.fest ? "Unpin" : "Pin", {r.x + r.b - 138, r.y + 10, 126, 34})) { n.fest = !n.fest; notizenSpeichern(); }
        if (knopf(l, gefragt(500 + i) ? "Sure?" : "Delete", {r.x + r.b - 138, r.y + 50, 126, 34}) && sicher(500 + i)) weg = i;
    }
    if (weg >= 0) { g_notiz = -1; g_notizen.erase(g_notizen.begin() + weg); notizenSpeichern(); }
    else if (neu >= 0 && neu != g_notiz) {
        const bool leer = g_notiz >= 0 && g_notizen[static_cast<size_t>(g_notiz)].text.find_first_not_of(" \n") == std::string::npos, davor = g_notiz < neu;
        notizFertig();  // löscht eine leer gebliebene
        g_notiz = neu - (leer && davor); g_schreib = stelle;
    } else if (neu >= 0) g_schreib = stelle;
    else if (m.klick && ueber({x, von, b, y - von})) notizFertig();
    return y - von;
}

// ---------- Armor Trims ----------
bool besatz(Leinwand& l, float x, float y, float b) {
    static int teil = 1;
    static float dreh = .5f, neig = .15f, altX = 0, altY = 0;
    static bool zieht = false, fertig = false;
    static trims::Stueck gemalt[4];
    static float gDreh = 0, gNeig = 0;
    static const char* const kItem[]{"_helmet", "_chestplate", "_leggings", "_boots"};
    bool neu = false;
    const Rechteck bild{x, y, static_cast<float>(trims::kB), static_cast<float>(trims::kH)};
    l.platte(bild, kGrube, false, true, ecken());
    if (klick(bild)) { zieht = true; altX = m.x; altY = m.y; }
    if (!m.links) zieht = false;
    if (zieht) { dreh = std::remainder(dreh + (m.x - altX) * .012f, 6.2831853f); neig = std::clamp(neig + (m.y - altY) * .008f, -1.2f, 1.2f); altX = m.x; altY = m.y; }
    bool gleich = g_grossVon == 2 && fertig && gDreh == dreh && gNeig == neig;
    for (int i = 0; i < 4; ++i) gleich &= gemalt[i] == g_besatz[i];
    if (!gleich) {
        g_gross.resize(static_cast<size_t>(weltkarte::kB) * weltkarte::kH);
        if (g_grossVon != 2) fertig = false;
        if (trims::malen(g_besatz, dreh, neig, g_gross.data(), weltkarte::kB)) { std::copy(g_besatz, g_besatz + 4, gemalt); gDreh = dreh; gNeig = neig; fertig = true; g_grossVon = 2; ++g_grossNr; }
    }
    if (fertig) { l.gross = g_gross.data(); l.grossNr = g_grossNr; l.grossbild(bild, {0, 0, bild.b, bild.h}, {}); }
    else mitte(l, "Loading...", bild, false, 2, kNeben);

    const float rx = x + bild.b + 18, rb = b - 18 - bild.b - 18;
    float ry = y;
    auto feld = [&](Rechteck r, const std::string& item, bool an) {
        l.platte(r, an ? akz(kKnopf) : kGrube, ueber(r) || an, !an);
        if (item.empty()) mitte(l, "X", r, true, 2, kNeben);
        else itemBild(l, "minecraft:" + item, {r.x + (r.b - 32) / 2, r.y + (r.h - 32) / 2, 32, 32});
        return klick(r);
    };
    const float tb = (rb - 3 * 8) / 4;
    for (int i = 0; i < 4; ++i) {
        const auto& g = g_besatz[i];
        if (feld({rx + static_cast<float>(i) * (tb + 8), ry, tb, 44}, g.material ? std::string(trims::kMaterial[g.material].item) + kItem[i] : "", teil == i)) teil = i;
    }
    trims::Stueck& s = g_besatz[teil];
    ry += 56;
    constexpr float k = 40, ab = 44;
    const int reihe = std::max(1, static_cast<int>((rb + 4) / ab));
    // Überschrift mit dem Namen der Auswahl, beim Draufzeigen dem des Feldes darunter
    auto gruppe = [&](const char* titel, int zahl, int& wert, auto&& item, auto&& name) {
        int zeigt = wert;
        const float oben = ry;
        ry += 26;
        for (int i = 0; i < zahl; ++i) {
            const Rechteck r{rx + static_cast<float>(i % reihe) * ab, ry + static_cast<float>(i / reihe) * ab, k, k};
            if (ueber(r)) zeigt = i;
            if (feld(r, item(i), wert == i)) { wert = i; neu = true; }
        }
        l.text(titel, rx, oben + 18, true, 2, kNeben);
        l.text(name(zeigt), rx + l.breite(titel, true, 2) + 12, oben + 18, true, 2, kText);
        ry += static_cast<float>((zahl + reihe - 1) / reihe) * ab + 8;
    };
    gruppe("Armor", teil ? trims::kMaterialien - 1 : trims::kMaterialien, s.material, [&](int i) { return i ? std::string(trims::kMaterial[i].item) + kItem[teil] : std::string(); }, [](int i) { return std::string(trims::kMaterial[i].name); });
    gruppe("Trim", trims::kMusterZahl, s.muster, [](int i) { return i ? std::string(trims::kMuster[i].datei) + "_armor_trim_smithing_template" : std::string(); }, [](int i) { return std::string(trims::kMuster[i].name); });
    l.text(s.muster ? std::string("Found in: ") + trims::kMuster[s.muster].fund : "No trim on this piece", rx, ry + 6, false, 2, kNeben);
    ry += 20;
    gruppe("Material", trims::kFarben, s.farbe, [](int i) { return std::string(trims::kFarbe[i].item); }, [](int i) { return std::string(trims::kFarbe[i].name); });
    const float kb = (rb - 10) / 2;
    if (knopf(l, "Use on All", {rx, ry, kb, 40})) {
        for (int i = 0; i < 4; ++i) if (i != teil) g_besatz[i] = {i && s.material == trims::kMaterialien - 1 ? g_besatz[i].material : s.material, s.muster, s.farbe};  // Schildkröte gibt es nur als Helm
        neu = true;
    }
    if (knopf(l, "Random", {rx + kb + 10, ry, kb, 40})) {
        static unsigned z = static_cast<unsigned>(GetTickCount64());
        auto zufall = [&](int n) { z = z * 1664525 + 1013904223; return static_cast<int>((z >> 16) % static_cast<unsigned>(n)); };
        const int mat = 1 + zufall(trims::kMaterialien - 2), mu = 1 + zufall(trims::kMusterZahl - 1), fa = zufall(trims::kFarben);
        for (auto& q : g_besatz) q = {mat, mu, fa};
        neu = true;
    }
    return neu;
}

// ---------- Weltkarte ----------
double g_wkX = 0, g_wkZ = 0;
int g_wkStufe = 2;
bool g_wkZieht = false, g_wkHoch = false;  // g_wkHoch = Höhe g_wkY statt Oberfläche
int g_wkY = 64;
void wkHoehe(int um) { if (g_wkHoch) g_wkY = std::clamp(g_wkY + um, -64, 320); }
welt::Blick g_wkBlick;  // zuletzt gesehen: zeichnet Minecraft die Welt gerade nicht, bleibt die Karte trotzdem stehen
void karteAuf() {
    welt::Blick& b = g_wkBlick;
    if (!welt::blick(b)) { melde("World Map", "Join a world first", &atlas::globus_klein); return; }
    g_wkX = b.x; g_wkZ = b.z; g_wkZieht = false; g_wkPunkt = -1; g_wkHoch = false;
    geheZu(Szene::Karte);
}
void weltkarteMalen(Leinwand& l, float B, float H) {
    const Rechteck f{20, 20, B - 40, H - 40}, k{f.x + 2, f.y + 58, f.b - 4, f.h - 58 - 40};
    if (welt::Blick neu; welt::blick(neu)) g_wkBlick = neu;
    const welt::Blick& b = g_wkBlick;
    static std::string weltName;
    static int dimension = 0;
    wegeWelt(b);
    if (b.welt != weltName || b.dimension != dimension) { weltName = b.welt; dimension = b.dimension; g_wkX = b.x; g_wkZ = b.z; g_wkZieht = g_wkHoch = false; }
    if (g_wkHoch && !ebeneErlaubt(b)) g_wkHoch = false;
    if (g_wkHoch) welt::ebeneFest(g_wkY);
    const bool karte = b.dimension != 1 || g_wkHoch;
    // Stufen: jeder n-te Block, ein Punkt ist „klein“ mal „mal“ groß. Er muss reichen, damit das Bild die ganze Fläche füllt
    static constexpr struct { int n; float mal; } kStufen[]{{4, 1}, {2, 1}, {1, 1}, {1, 2}, {1, 4}};
    const float klein = std::max(2.f, std::ceil(std::max(k.b / (weltkarte::kB - 8), k.h / (weltkarte::kH - 8)))), mx = k.x + k.b / 2, mz = k.y + k.h / 2;
    double pro = 0;  // Blöcke je Punkt auf dem Schirm
    auto stufe = [&] { pro = kStufen[g_wkStufe].n / static_cast<double>(klein * kStufen[g_wkStufe].mal); };
    stufe();
    auto zoome = [&](int um, float ax, float az) {  // was unter der Maus liegt, bleibt dort
        const double wx = g_wkX + (ax - mx) * pro, wz = g_wkZ + (az - mz) * pro;
        g_wkStufe = std::clamp(g_wkStufe + um, 0, static_cast<int>(std::size(kStufen)) - 1);
        stufe();
        g_wkX = wx - (ax - mx) * pro; g_wkZ = wz - (az - mz) * pro;
    };

    l.platte(f, akz(kFenster), false, false, ecken());
    static const char* const kDimension[]{"Overworld", "Nether", "The End"};
    l.text("World Map", f.x + 18, f.y + 37, true, 2, kText);
    l.text((b.welt.empty() ? std::string() : kuerzen(b.welt, 40) + ", ") + kDimension[std::clamp(b.dimension, 0, 2)], f.x + 36 + l.breite("World Map", true, 2), f.y + 37, false, 2, kNeben);
    const Rechteck zu{f.x + f.b - 46, f.y + 12, 34, 34};
    l.platte(zu, akz(ueber(zu) ? kKnopfHover : kKnopf), ueber(zu), false, ecken());
    kreuz(l, zu, ueber(zu) ? kWeiss : kText);
    if (klick(zu)) { geheZu(Szene::Spiel); return; }
    if (knopf(l, "+", {zu.x - 46, zu.y, 34, 34})) zoome(1, mx, mz);
    if (knopf(l, "-", {zu.x - 88, zu.y, 34, 34})) zoome(-1, mx, mz);
    if (knopf(l, "Find Me", {zu.x - 222, zu.y, 126, 34})) { g_wkX = b.x; g_wkZ = b.z; }
    if (knopf(l, g_wkHoch ? "Height" : "Surface", {zu.x - 410, zu.y, 180, 34})) {
        if (g_wkHoch) g_wkHoch = false;
        else if (!erlaubnis(b, "[minimap]").frei) melde("Map shows the surface", "Height needs [basalt] in name", &atlas::globus_klein);
        else { g_wkHoch = true; g_wkY = static_cast<int>(std::floor(b.y - 1.61f)); }
    }
    if (g_wkHoch) {
        if (knopf(l, "+10", {zu.x - 472, zu.y, 54, 34})) wkHoehe(10);
        mitte(l, "Y " + std::to_string(g_wkY), {zu.x - 552, zu.y, 76, 34}, true, 2, kWeiss);
        if (knopf(l, "-10", {zu.x - 610, zu.y, 54, 34})) wkHoehe(-10);
    }

    const bool drin = ueber(k);
    if (drin && m.rad != 0 && g_wkHoch && (eingabe::unten(VK_LSHIFT) || eingabe::unten(VK_RSHIFT))) wkHoehe(m.rad > 0 ? 1 : -1);
    else if (drin && m.rad != 0) zoome(m.rad > 0 ? 1 : -1, m.x, m.y);
    if (g_wkPunkt >= static_cast<int>(g_punkte.size()) || !karte) g_wkPunkt = -1;
    const float zb = std::min(860.f, k.b - 20);
    const Rechteck zeile{std::round(mx - zb / 2), k.y + 10, zb, 54};  // der angeklickte Waypoint
    const Rechteck radFeld{zeile.x, zeile.y + 60, 460, kRadFeldH};
    const bool inZeile = g_wkPunkt >= 0 && (ueber(zeile) || (g_punktFarbe == g_wkPunkt && ueber(radFeld)));
    bool doppelt = false;  // Doppelklick auf eine freie Stelle setzt einen Waypoint
    if (m.klick && drin && !inZeile) {
        int neu = -1;
        float nah = 13;
        if (karte && g_weltWerte.punkte) for (int i = 0; i < static_cast<int>(g_punkte.size()); ++i) if (const auto& q = g_punkte[static_cast<size_t>(i)]; q.an && q.dimension == b.dimension) {
            const float weit = std::hypot(static_cast<float>(mx + (q.x + .5 - g_wkX) / pro) - m.x, static_cast<float>(mz + (q.z + .5 - g_wkZ) / pro) - m.y);
            if (weit < nah) { nah = weit; neu = i; }
        }
        g_wkPunkt = punktFertigUnd(neu);
        g_punktFarbe = -1;
        if (neu >= 0) m.klick = false;
        static ULONGLONG davor = 0;
        static float davorX = 0, davorY = 0;
        const ULONGLONG jetzt = GetTickCount64();
        doppelt = neu < 0 && jetzt - davor <= GetDoubleClickTime() && std::hypot(m.x - davorX, m.y - davorY) < 8;
        davor = doppelt || neu >= 0 ? 0 : jetzt; davorX = m.x; davorY = m.y;
    }
    static double vonX = 0, vonZ = 0;
    static float abX = 0, abZ = 0;
    if (!inZeile && klick(k)) { g_wkZieht = true; vonX = g_wkX; vonZ = g_wkZ; abX = m.x; abZ = m.y; }
    if (!m.links) g_wkZieht = false;
    if (g_wkZieht) { g_wkX = vonX - (m.x - abX) * pro; g_wkZ = vonZ - (m.y - abZ) * pro; }
    g_wkX = std::clamp(g_wkX, -3e7, 3e7); g_wkZ = std::clamp(g_wkZ, -3e7, 3e7);
    const int n = kStufen[g_wkStufe].n, ix = static_cast<int>(std::floor(g_wkX)), iz = static_cast<int>(std::floor(g_wkZ));

    l.flaeche(k, hex(0x1E1E1F, .92f));
    if (!karte) mitte(l, "The Nether has no surface. Click \"Surface\" to switch to heights", k, false, 2, kNeben);
    else {
        static int gx = 0, gz = 0, gn = 0;
        static unsigned stand = 0;
        static ULONGLONG zeit = 0;
        static int gy = 0;  // Höhe im Bild, kOben = Oberfläche
        constexpr int kOben = 9999;
        const int hy = g_wkHoch ? g_wkY : kOben;
        const int rx = static_cast<int>(std::floor(static_cast<double>(ix) / n)), rz = static_cast<int>(std::floor(static_cast<double>(iz) / n));
        const ULONGLONG jetzt = GetTickCount64();
        const unsigned s = weltkarte::stand();
        if (g_grossVon != 1 || rx != gx || rz != gz || n != gn || hy != gy || ((s != stand || g_wkHoch) && jetzt - zeit > 250)) {
            g_gross.resize(static_cast<size_t>(weltkarte::kB) * weltkarte::kH);
            weltkarte::bild(ix, iz, n, g_gross.data());
            if (g_wkHoch) {  // was um den Spieler geladen ist, in der gewählten Höhe, der Rest der Oberfläche dunkel
                for (auto& q : g_gross) if (q) q = 0xFF000000u | (q >> 2 & 0x3F3F3F);
                welt::ebeneBild(ix, iz, n, weltkarte::kB, weltkarte::kH, g_gross.data());
            }
            gy = hy; gx = rx; gz = rz; gn = n; stand = s; zeit = jetzt; g_grossVon = 1; ++g_grossNr;
        }
        l.gross = g_gross.data(); l.grossNr = g_grossNr;
        const float p = klein * kStufen[g_wkStufe].mal, pb = k.b / p, ph = k.h / p;
        l.grossbild(k, {static_cast<float>(g_wkX / n - (gx - weltkarte::kB / 2)) - pb / 2, static_cast<float>(g_wkZ / n - (gz - weltkarte::kH / 2)) - ph / 2, pb, ph}, {});
        l.schnittSetzen(k);
        auto wo = [&](double x, double z) { return std::pair{static_cast<float>(mx + (x - g_wkX) / pro), static_cast<float>(mz + (z - g_wkZ) / pro)}; };
        if (g_weltWerte.punkte) for (auto& q : g_punkte) if (q.an && q.dimension == b.dimension) {
            const bool gewaehlt = g_wkPunkt >= 0 && &q == &g_punkte[static_cast<size_t>(g_wkPunkt)];
            const auto [px, py] = wo(q.x + .5, q.z + .5);
            if (!k.drin(px, py)) continue;
            l.flaeche({std::round(px) - 7, std::round(py) - 7, 14, 14}, hex(q.farbe), gewaehlt || (drin && !inZeile && std::hypot(px - m.x, py - m.y) < 13) ? kWeiss : grau(0, .9f), 2);
            const Rechteck u{std::round(px - l.breite(q.name, true, 1) / 2 - 5), std::round(py) + 10, l.breite(q.name, true, 1) + 10, 17};
            l.flaeche(u, grau(0, .6f));
            mitte(l, q.name, u, true, 1, kWeiss);
        }
        const auto [px, py] = wo(b.x, b.z);
        l.pfeil({std::round(px) - 12, std::round(py) - 12, 24, 24}, (b.drehung - 180) * .0174533f, kWeiss, grau(0, .9f));
        l.schnittWeg();
        if (drin) {
            int ort[3]{static_cast<int>(std::floor(g_wkX + (m.x - mx) * pro)), 0, static_cast<int>(std::floor(g_wkZ + (m.y - mz) * pro))};
            const bool hoch = g_wkHoch ? welt::hoeheEbene(ort[0], ort[2], ort[1]) : welt::hoehe(ort[0], ort[2], ort[1]);
            l.text("X " + std::to_string(ort[0]) + (hoch ? "   Y " + std::to_string(ort[1]) : "") + "   Z " + std::to_string(ort[2]), f.x + 18, f.y + f.h - 14, false, 2, kText);
            ort[1] = hoch ? ort[1] + 1 : static_cast<int>(std::floor(b.y - 1.61f));
            if (doppelt && !inZeile) { punktNameFertig(true); if (punktHinzu(ort)) g_wkPunkt = 0; }
        }
        if (g_wkPunkt >= 0) {
            PunktKlick pk;
            punktZeile(l, zeile, g_wkPunkt, pk);
            if (g_punktFarbe == g_wkPunkt) punktFarbFeld(l, radFeld, g_wkPunkt);
            if (m.klick && inZeile) { punktNameFertig(true); m.klick = false; }
            punktAusfuehren(pk);
            if (pk.weg >= 0) g_wkPunkt = -1;
        }
    }
    const std::string hilfe = g_wkHoch ? tastenName(g_karte.hoeher) + " / " + tastenName(g_karte.tiefer) + " or Shift + wheel: height    Wheel: zoom    Double click: new waypoint" : "Drag: move    Wheel: zoom    Click a waypoint: edit    Double click: new one";
    l.text(hilfe, f.x + f.b - 18 - l.breite(hilfe, true, 1), f.y + f.h - 16, true, 1, kNeben);
}

// ---------- Calculator ----------
// Rechts stehen die Items aus dem Inventar und der eigene Ort: ein Klick setzt die Zahl in die Rechnung ein
constexpr size_t kRechnungMax = 120;
constexpr float kRechnerH = 480;  // so hoch malt rechnerSeite
bool rechnerOffen() { return g_szene == Szene::Menue && g_extra == kRechner; }
void rechnerTippen(const std::string& t) {
    const bool weiter = !t.empty() && std::string_view("+-*/^!%m)").find(t[0]) != std::string_view::npos;  // danach geht es mit dem Ergebnis weiter
    if (g_r.fertig && !weiter) g_r.text.clear();
    g_r.fertig = false;
    if (g_r.text.size() + t.size() <= kRechnungMax) g_r.text += t;
}
void rechnerZahl(double w) {  // aus Inventar, Ort, Speicher: hängt sich mit + an, damit nicht aus 5 und 64 die 564 wird
    const std::string z = rechner::schreibe(w);
    if (g_r.fertig) g_r.text.clear();
    const char e = g_r.text.empty() ? '(' : g_r.text.back();
    const bool plus = (e >= '0' && e <= '9') || (e >= 'a' && e <= 'z' && !g_r.text.ends_with("mod")) || e == ')' || e == '!' || e == '%' || e == '.';
    g_r.fertig = false;
    rechnerTippen((plus ? "+" : "") + z);
}
bool rechnerWert(double& w, std::string& fehler) {
    try { w = rechner::rechne(g_r.text, g_r.grad); return true; } catch (const std::runtime_error& e) { fehler = e.what(); return false; }
}
void rechnerGleich() {
    double w; std::string f;
    if (g_r.fertig || !rechnerWert(w, f)) return;
    const std::string e = rechner::schreibe(w);
    g_r.oben = g_r.text == e ? "" : g_r.text + " =";  // eine Zahl allein ist keine Rechnung
    if (!g_r.oben.empty()) g_r.alt.insert(g_r.alt.begin(), {g_r.text, e});
    if (g_r.alt.size() > 30) g_r.alt.pop_back();
    g_r.text = e; g_r.fertig = true;
}
void rechnerWeg() {  // letztes Zeichen, ganze Wörter auf einmal
    auto& t = g_r.text;
    if (g_r.fertig) { t.clear(); g_r.fertig = false; return; }
    for (const std::string_view w : {"sqrt(", "sin(", "cos(", "tan(", "log(", "abs(", "ln(", "mod", "pi"}) if (t.ends_with(w)) { t.resize(t.size() - w.size()); return; }
    if (!t.empty()) t.pop_back();
}
void rechnerBuchstabe(int c) {
    if (c == 13 || c == '=') rechnerGleich();
    else if (c == 8) rechnerWeg();
    else if (c == 0xB2) rechnerTippen("^2");
    else if (c == 0xD7) rechnerTippen("*");
    else if (c == 0xF7) rechnerTippen("/");
    else {
        if (c >= 'A' && c <= 'Z') c += 32;
        if (c == 'x' || c == ':') c = c == 'x' ? '*' : '/';
        if (c > 32 && c < 127 && std::string_view("0123456789.,+-*/^()!%sincotaqrlgbmdpe").find(static_cast<char>(c)) != std::string_view::npos) rechnerTippen(std::string(1, static_cast<char>(c)));
    }
}
bool rechnerKnopf(Leinwand& l, const std::string& s, Rechteck r, int art, float mal = 2) {  // art: 0 Zahl, 1 Funktion, 2 Ergebnis
    l.platte(r, art == 2 ? akz(ueber(r) ? 1.f : .85f) : akz(ueber(r) ? kKnopfHover : art ? kStartKnopf : kKnopf), ueber(r), false, ecken());
    mitte(l, s, r, false, mal, art == 2 ? grau(.07f, 1) : kText);
    return klick(r);
}
float rechnerSeite(Leinwand& l, float x, float y, float b) {
    if (teile::kaputtSchalter(g_einst, "calculator") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
    constexpr float lb = 510, ab = 4;
    // Anzeige
    const Rechteck a{x, y, lb, 84};
    l.platte(a, kGrube, false, true, ecken());
    double w = 0; std::string fehler;
    const bool gut = rechnerWert(w, fehler);
    std::string gross = g_r.text.empty() ? "0" : g_r.text;
    while (l.breite(gross, false, 3) > lb - 28) gross.erase(0, 1);
    l.text(gross, a.x + lb - 14 - l.breite(gross, false, 3), a.y + 48, false, 3, kWeiss);
    if (g_r.fertig) {  // die Rechnung bleibt über dem Ergebnis stehen
        std::string r = g_r.oben;
        while (l.breite(r, false, 1) > lb - 28) r.erase(0, 1);
        l.text(r, a.x + lb - 14 - l.breite(r, false, 1), a.y + 16, false, 1, kNeben);
    }
    const std::string st = gut ? rechner::stacks(w) : "", unten = gut ? (g_r.fertig || g_r.text == rechner::schreibe(w) ? "" : "= " + rechner::schreibe(w)) : fehler;
    l.text(unten, a.x + lb - 14 - l.breite(unten, false, 2), a.y + 74, false, 2, gut || fehler.empty() ? kText : kDefekt);
    if (!st.empty()) l.text(st, a.x + 14, a.y + 74, false, l.breite(st, false, 2) + l.breite(unten, false, 2) < lb - 50 ? 2.f : 1.f, akz(1));
    // Winkel, Speicher, Stack
    float ky = y + a.h + 8;
    const float kb = (lb - 6 * ab) / 7;
    auto klein7 = [&](int i, const char* s) { return rechnerKnopf(l, s, {x + static_cast<float>(i) * (kb + ab), ky, kb, 30}, 1); };
    if (klein7(0, g_r.grad ? "DEG" : "RAD")) g_r.grad = !g_r.grad;
    if (klein7(1, "MC")) { g_r.speicher = 0; g_r.gemerkt = false; }
    if (klein7(2, "MR") && g_r.gemerkt) rechnerZahl(g_r.speicher);
    if (klein7(3, "M+") && gut) { g_r.speicher += w; g_r.gemerkt = true; }
    if (klein7(4, "M-") && gut) { g_r.speicher -= w; g_r.gemerkt = true; }
    if (klein7(5, "MS") && gut) { g_r.speicher = w; g_r.gemerkt = true; }
    if (klein7(6, "x 64") && !g_r.text.empty()) { g_r.fertig = false; rechnerTippen("*64"); }
    ky += 38;
    // Tasten: Aufschrift, was sie tippt. Leer = eigene Aufgabe
    static constexpr struct { const char *s, *t; } kTasten[7][5]{
        {{"sin", "sin("}, {"cos", "cos("}, {"tan", "tan("}, {"C", ""}, {"←", ""}},
        {{"x²", "^2"}, {"1/x", ""}, {"|x|", ""}, {"π", "pi"}, {"mod", "mod"}},
        {{"sqrt", "sqrt("}, {"(", "("}, {")", ")"}, {"n!", "!"}, {"÷", "/"}},
        {{"x^y", "^"}, {"7", "7"}, {"8", "8"}, {"9", "9"}, {"×", "*"}},
        {{"10^x", "10^"}, {"4", "4"}, {"5", "5"}, {"6", "6"}, {"-", "-"}},
        {{"log", "log("}, {"1", "1"}, {"2", "2"}, {"3", "3"}, {"+", "+"}},
        {{"ln", "ln("}, {"+/-", ""}, {"0", "0"}, {".", "."}, {"=", ""}}};
    const float tb = (lb - 4 * ab) / 5, th = 44;
    for (int r = 0; r < 7; ++r) for (int s = 0; s < 5; ++s) {
        const auto& q = kTasten[r][s];
        const bool zahl = (r >= 3 && s >= 1 && s <= 3);
        if (!rechnerKnopf(l, q.s, {x + static_cast<float>(s) * (tb + ab), ky + static_cast<float>(r) * (th + ab), tb, th}, r == 6 && s == 4 ? 2 : zahl ? 0 : 1)) continue;
        auto um = [&](const char* vorn) { if (!g_r.text.empty() && g_r.text.size() < kRechnungMax - 6) { g_r.text = vorn + g_r.text + ")"; g_r.fertig = false; } };
        if (*q.t) rechnerTippen(q.t);
        else if (r == 0 && s == 3) { g_r.text.clear(); g_r.fertig = false; }
        else if (r == 0) rechnerWeg();
        else if (r == 1) um(s == 1 ? "1/(" : "abs(");
        else if (s == 1) um("-(");
        else rechnerGleich();
    }
    ky += 7 * (th + ab);

    // Rechts: Inventar oder Verlauf
    const float rx = x + lb + 16, rb = b - 18 - lb - 16;
    for (int i = 0; i < 2; ++i) {
        const Rechteck q{rx + static_cast<float>(i) * (rb / 2 + 2), y, rb / 2 - 2, 36};
        const bool an = g_r.verlauf == (i == 1);
        l.platte(q, akz(an ? kKnopf : ueber(q) ? kKnopfHover : kStartKnopf), an || ueber(q), false, ecken());
        mitte(l, i ? "History" : "Items", q, true, 2, an ? kWeiss : kText);
        if (klick(q)) { g_r.verlauf = i == 1; g_r.roll = 0; }
    }
    float ry = y + 44;
    if (!g_r.verlauf) {
        spiel::Ort o; welt::Blick v; bool da = false, dim = false;
        try { da = spiel::ort(o); } catch (const std::exception&) {}  // ohne Ort und Inventar rechnet es trotzdem
        try { dim = welt::blick(v); } catch (const std::exception&) {}
        if (da) {
            const int xyz[]{static_cast<int>(std::floor(o.x)), static_cast<int>(std::floor(o.y)), static_cast<int>(std::floor(o.z))};
            const float ob = (rb - 2 * ab) / 3;
            for (int i = 0; i < 3; ++i) if (rechnerKnopf(l, std::string(1, "XYZ"[i]) + " " + std::to_string(xyz[i]), {rx + static_cast<float>(i) * (ob + ab), ry, ob, 32}, 1, l.breite("X " + std::to_string(xyz[i]), false, 2) > ob - 8 ? 1.f : 2.f)) rechnerZahl(xyz[i]);
            ry += 38;
            if (dim && v.dimension != 2) {  // ein Block im Nether sind acht in der Oberwelt
                const bool nether = v.dimension == 1;
                auto dort = [&](float k) { return std::to_string(static_cast<int>(std::floor(nether ? k * 8 : k / 8))); };
                l.text(std::string(nether ? "Overworld " : "Nether ") + dort(o.x) + ", " + dort(o.z), rx + 4, ry + 20, false, 2, kNeben);
                ry += 32;
            }
        }
    }
    if (g_r.verlauf && !g_r.alt.empty()) {
        if (rechnerKnopf(l, "Clear", {rx, ry, rb, 32}, 1)) { g_r.alt.clear(); g_r.roll = 0; }
        ry += 38;
    }
    const Rechteck feld{rx, ry, rb, ky - ab - ry};
    l.platte(feld, kGrube, false, true, ecken());
    const Rechteck in{feld.x + 2, feld.y + 4, feld.b - 4, feld.h - 8};
    if (ueber(in)) { g_r.roll -= m.rad * 40; m.rad = 0; }
    g_r.roll = std::clamp(g_r.roll, 0.f, g_r.max);
    l.schnittSetzen({in.x, std::max(in.y, g_feld.y), in.b, std::max(0.f, std::min(in.y + in.h, g_feld.y + g_feld.h) - std::max(in.y, g_feld.y))});
    float zy = in.y - g_r.roll, zh = 40; int n = 0;
    auto zeile = [&](auto&& malen) {  // gibt true, wenn angeklickt
        const Rechteck q{in.x, zy, in.b - (g_r.max > 0 ? 10 : 0), zh}; zy += zh; ++n;
        if (q.y > in.y + in.h || q.y + q.h < in.y) return false;
        const bool u = ueber(q) && ueber(in);
        if (u) l.flaeche(q, akz(.25f));
        malen(q);
        return u && klick(q);
    };
    if (g_r.verlauf) {
        zh = 52;
        std::string nimm;
        for (auto& [r, e] : g_r.alt) if (zeile([&](const Rechteck& q) {
            std::string k = r; while (l.breite(k, false, 1) > q.b - 24) k.pop_back();
            l.text(k, q.x + 10, q.y + 18, false, 1, kNeben); l.text("= " + e, q.x + 10, q.y + 42, false, 2, kText); })) nimm = e;
        if (!nimm.empty()) { rechnerZahl(rechner::rechne(nimm, true)); }
        if (!n) l.text("Nothing calculated yet", in.x + 10, in.y + 28, false, 2, kNeben);
    } else {
        welt::Habe h; bool lesbar = false;
        try { lesbar = welt::habe(h); } catch (const std::exception&) {}
        std::vector<std::pair<std::string, int>> summe;
        for (auto& d : h.inventar) {
            if (d.anzahl <= 0) continue;
            const auto f = std::find_if(summe.begin(), summe.end(), [&](auto& q) { return q.first == d.name; });
            if (f == summe.end()) summe.emplace_back(d.name, d.anzahl); else f->second += d.anzahl;
        }
        std::stable_sort(summe.begin(), summe.end(), [](auto& p, auto& q) { return p.second > q.second; });
        for (auto& [name, zahl] : summe) if (zeile([&](const Rechteck& q) {
            const std::string z = std::to_string(zahl);
            if (itemBild(l, name, {q.x + 6, q.y + 4, 32, 32}) == itembilder::Stand::Fehlt) l.symbol(atlas::kiste_klein, q.x + 6, q.y + 4, 1, kNeben);
            std::string k = itemName(name); const float platz = q.b - 60 - l.breite(z, false, 2);
            const float mal = l.breite(k, false, 2) > platz ? 1.f : 2.f;
            while (l.breite(k, false, mal) > platz) k.pop_back();
            l.text(k, q.x + 46, q.y + 27, false, mal, kText); l.text(z, q.x + q.b - 8 - l.breite(z, false, 2), q.y + 27, false, 2, kWeiss); })) rechnerZahl(zahl);
        if (!n) l.text(lesbar ? "Your inventory is empty" : "Join a world to see items", in.x + 10, in.y + 28, false, 2, kNeben);
    }
    g_r.max = std::max(0.f, static_cast<float>(n) * zh - in.h);
    if (g_r.max > 0) { const float bh = in.h * in.h / (in.h + g_r.max); l.flaeche({in.x + in.b - 7, in.y + (in.h - bh) * g_r.roll / g_r.max, 5, bh}, akz(.55f)); }
    l.schnittSetzen(g_feld);
    return ky - y + 14;
}

// Kleiner Bildschirm auf der Seite eines Moduls: die Anzeige lässt sich dort gleich verschieben, ohne HUD-Editor
float schirmMini(Leinwand& l, int nr, float x, float y, float b) {
    auto& q = g_module[nr];
    const float mb = 384, k = mb / g_schirmB, mh = std::round(g_schirmH * k);
    const Rechteck f{x + 12, y + 10, mb, mh};
    l.platte({f.x - 2, f.y - 2, f.b + 4, f.h + 4}, kGrube, false, true);
    auto ort = [&](const Modul& w) {
        const float g = w.s.groesse / 100.f, wb = std::max(w.b, 60.f) * g, wh = std::max(w.h, 28.f) * g;  // noch nie gezeichnet: ungefähr
        return Rechteck{hudX(w, wb, g_schirmB), hudY(w, wh, g_schirmH), wb, wh};
    };
    auto klein = [&](const Rechteck& r) { return Rechteck{std::round(f.x + r.x * k), std::round(f.y + r.y * k), std::max(6.f, std::round(r.b * k)), std::max(5.f, std::round(r.h * k))}; };
    l.flaeche({f.x + f.b / 2 - 44, f.y + f.h - 8, 88, 6}, grau(1, .18f));  // Schnellleiste, zum Zurechtfinden
    for (int i = 0; i < kAnzahl; ++i) if (i != nr && i != kEssen && g_module[i].hud && zustand(g_module[i]) == Zustand::An) l.flaeche(klein(ort(g_module[i])), grau(1, .14f));
    Rechteck r = ort(q);
    static float zx = 0, zy = 0;
    if (klick(f)) {  // daneben geklickt: die Anzeige springt mit der Mitte dorthin
        const float px = (m.x - f.x) / k, py = (m.y - f.y) / k;
        const bool drauf = klein(r).drin(m.x, m.y);
        zx = drauf ? px - r.x : r.b / 2; zy = drauf ? py - r.y : r.h / 2;
        g_miniZieh = true;
    }
    if (g_miniZieh) {
        r = ort(q);
        q.s.x = std::round(std::clamp((m.x - f.x) / k - zx, 0.f, std::max(0.f, g_schirmB - r.b)));
        if (nr == kInfo && std::abs(q.s.x + r.b / 2 - g_schirmB / 2) < 12) q.s.x = kMittig;
        q.s.y = std::round(std::clamp((m.y - f.y) / k - zy, 0.f, std::max(0.f, g_schirmH - r.h)));
        r = ort(q);
        if (!m.links) { g_miniZieh = false; merken(); }
    }
    const Rechteck a = klein(r);
    l.flaeche(a, akz(.9f), kWeiss, g_miniZieh || ueber(f) ? 2.f : 1.f);
    const float rx = f.x + f.b + 24, rb = b - 18 - (rx - x);
    absatz(l, "Drag it on the small screen, or move it on the real one.", rx, f.y + 18, rb, 2, kNeben);
    if (zustand(q) == Zustand::An && knopf(l, "Move on Screen", {rx, f.y + 74, 240, 42})) { g_editorVon = nr; geheZu(Szene::Editor); }
    if (knopf(l, "Reset Position", {rx, f.y + 126, 240, 42})) { const Stil d = q.standard(); q.s.x = d.x; q.s.y = d.y; merken(); }
    return 10 + std::max(mh, 168.f) + 16;
}
float einstellungen(Leinwand& l, float x, float y, float b) {
    std::string info = g_offen < kAussehen ? g_module[g_offen].text : g_offen == kAussehen ? "Themes color all menus, Minecraft after a restart" : g_offen == kBesatz ? "Drag the figure to turn it" : g_offen == kHandel ? "See locked villager trades early, after a restart" : "Tap it to open and close the menu";
    if (g_offen == kRennen) {
        info = "Your keys: ";
        for (auto& u : g_umschalter) info += (&u == g_umschalter ? "" : ", ") + (u.taste == VK_LBUTTON ? "Left Click" : u.taste == VK_RBUTTON ? "Right Click" : u.taste ? tastenName(u.taste) : std::string("-"));
        for (auto& u : g_umschalter) if (u.wahl && !u.grund.empty()) info = std::string(u.name) + ": " + u.grund;
    }
    l.text(info, x + 12, y + 26, false, 2, kText);
    l.flaeche({x, y + 48, b - 18, 2}, akz(.6f));
    Zeilen z{l, x, y + 64, b};
    if (g_offen == kZoom) {
        z.titel("Control");
        z.taste("Zoom Key", g_zoom.taste, false);
        z.liste("Use", g_zoom.halten, "Hold Key", "Press Once");
        z.titel("Zoom");
        z.regler("Start Zoom", g_zoom.staerke, 2, 20, 1, 4);
        z.haken("Smooth Zoom", g_zoom.weich);
        z.haken("Slower Mouse", g_zoom.ruhig);
    } else if (g_offen == kHell) {
        z.titel("Display");
        z.regler("Strength", g_hellStaerke, 10, 100, 10, 100);
    } else if (g_offen == kKreuz) {
        z.titel("Style");
        z.liste("Style", g_kreuz.art, {"Minecraft", "See-Through", "Solid"});
        z.titel(g_kreuz.art ? "Shape" : "Preview");
        z.kreuz();
        if (g_kreuz.art) {
            z.titel("Display");
            z.regler("Size", g_kreuz.groesse, 1, 8, 1, 3);
            z.regler("Opacity", g_kreuz.deckkraft, 10, 100, 5, 100);
            if (g_kreuz.art == 2) z.haken("Outline", g_kreuz.rand);
            z.farbe("Color", g_kreuz.farbe, {0xFFFFFF, 0xABABAB, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444});
        }
        z.titel("When You Can Hit");
        if (!welt::fehler(welt::Wesen).empty()) z.hinweis("Not available in this Minecraft version");
        else {
            z.haken("Change Color", g_kreuz.treffer);
            if (g_kreuz.treffer) {
                z.farbe("Hit Color", g_kreuz.trefferFarbe, {0xEF4444, 0xFFFFFF, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xF97316});
                if (g_kreuz.art < 2) z.liste("Hit Style", g_kreuz.trefferDurch, "See-Through", "Solid");
            }
        }
    } else if (g_offen == kRechner) {
        z.fenster("Open Calculator", kRechner);
        z.titel("Control");
        z.taste("Open Calculator Key", g_rechnerTaste, false);
    } else if (g_offen == kWege) {
        z.fenster("Open Waypoints", kWege);
        z.titel("Control");
        z.taste("Open Waypoints Key", g_wege.taste, true);
        z.taste("Add Waypoint Here Key", g_wege.schnell, true);
        z.titel("Display");
        z.haken("Names", g_wege.name);
        z.haken("Distance", g_wege.entfernung);
        z.regler("Size", g_wege.groesse, 50, 200, 10, 100);
        z.regler("Hide Beyond (0 is off)", g_wege.weit, 0, 5000, 100, 0);
    } else if (g_offen == kKarte) {
        auto& s = g_module[g_offen].s;
        z.titel("Display");
        z.regler("Size", s.groesse, 50, 200, 10, 100);
        z.regler("Blocks Around You", g_karte.bloecke, 24, 96, 8, 48);
        z.liste("Shape", g_karte.rund, "Round", "Square");
        z.liste("Up Is", g_karte.drehen, "Where You Look", "North");
        z.haken("Waypoints", g_karte.punkte);
        z.haken("Position Below", g_karte.ort);
        z.titel("Height");
        z.liste("Map Shows", g_karte.ebene, "Your Height", "Surface");
        if (g_karte.ebene) {
            z.regler("Height Above or Below You", g_karte.versatz, -64, 64, 1, 0);
            z.taste("Show Higher Key", g_karte.hoeher, false);
            z.taste("Show Lower Key", g_karte.tiefer, false);
        }
    } else if (g_offen == kFrei) {
        z.titel("Control");
        z.taste("Freelook Key", g_frei.taste, false);
        z.liste("Use", g_frei.halten, "Hold Key", "Press Once");
    } else if (g_offen == kF3) {
        z.titel("Control");
        z.taste("Show and Hide Key", g_f3.taste, false);
        z.titel("Display");
        z.haken("Hide Other Displays", g_f3.allein);
        z.regler("Size", g_f3.groesse, 50, 200, 10, 100);
    } else if (g_offen == kListe) {
        z.titel("Control");
        z.taste("Hold Key", g_liste.taste, false);
        z.titel("Display");
        z.haken("Server or World Name", g_liste.welt);
        z.haken("Number of Players", g_liste.zahl);
        z.regler("Size", g_liste.groesse, 50, 200, 10, 100);
        z.titel("Colors");
        z.haken("Color by Role", g_liste.rollen);
        if (g_liste.rollen) z.gruppe("Role Colors", nullptr, [&] { for (int i = 0; i < 4; ++i) z.farbe(kRollen[i].name, g_liste.farbe[i], {0xFFFFFF, 0xA6A3A0, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444}); });
    } else if (g_offen == kUmriss) {
        z.titel("Display");
        z.regler("Thickness", g_umriss.dick, 1, 10, 1, 3);
        z.regler("Opacity", g_umriss.deckkraft, 10, 100, 5, 100);
        z.titel("Color");
        z.liste("Style", g_umriss.regenbogen, "Rainbow", "One Color");
        if (g_umriss.regenbogen) z.regler("Rainbow Speed", g_umriss.tempo, 1, 20, 1, 5);
        else z.farbe("Color", g_umriss.farbe, {0xFFFFFF, 0x111111, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444});
    } else if (g_offen == kFlug) {
        z.titel("Control");
        z.taste("Freecam Key", g_flug.taste, false);
        z.titel("Flight");
        z.regler("Speed (Blocks per Second)", g_flug.tempo, 2, 40, 1, 10);
        z.haken("See Yourself", g_flug.selbst);
        z.titel("Servers");
        z.regler("Range on Other Servers", g_flug.weite, 16, 96, 8, 48);
        z.haken("Through Walls on [basalt] Servers", g_flug.durch);
    } else if (g_offen == kShulker) {
        z.titel("Display");
        z.regler("Size", g_shulkerGroesse, 50, 150, 10, 100);
    } else if (g_offen == kChunks) {
        z.titel("Lines");
        z.haken("Grid", g_chunks.gitter);
        z.haken("Corners of Nearby Chunks", g_chunks.nachbarn);
        z.haken("Also Below You", g_chunks.unten);
        z.titel("Display");
        z.regler("Thickness", g_chunks.dick, 1, 8, 1, 2);
        z.farbe("Color", g_chunks.farbe, {0xFFD84A, 0xFFFFFF, 0x111111, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444});
    } else if (g_offen == kIchName) {
        z.titel("Display");
        z.liste("Style", g_namen.art, {"Minecraft", "Frame", "Badge"});
        z.haken("From Behind Too", g_namen.hinten);
        z.farbe("Color", g_namen.farbe, {0xFFFFFF, 0xA6A3A0, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444});
        z.regler("Size", g_namen.groesse, 50, 200, 10, 100);
    } else if (g_offen == kLeben) {
        z.titel("Display");
        z.liste("Show", g_leben.art, {"Bar and Number", "Number", "Bar"});
        z.regler("Range", g_leben.weite, 8, 64, 8, 32);
        z.regler("Size", g_leben.groesse, 50, 200, 10, 100);
        z.titel("Show For");
        z.haken("Players", g_leben.spieler);
        z.haken("Mobs", g_leben.mobs);
        z.haken("Yourself (F5)", g_leben.selbst);
        z.titel("Colors");
        z.liste("Color", g_leben.nachLeben, "By Health", "One Color");
        if (g_leben.nachLeben) {
            z.farbe("High", g_leben.voll, {0x5FD35F, 0xFFD84A, 0xEF4444, 0xFFFFFF, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899});
            z.farbe("Medium", g_leben.halb, {0xFFD84A, 0x5FD35F, 0xEF4444, 0xFFFFFF, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899});
            z.farbe("Low", g_leben.leer, {0xEF4444, 0x5FD35F, 0xFFD84A, 0xFFFFFF, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899});
        } else z.farbe("Bar Color", g_leben.farbe, {0xEF4444, 0x5FD35F, 0xFFD84A, 0xFFFFFF, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899});
    } else if (g_offen == kKaesten) {
        z.titel("Entities");
        for (int i = 0; i < 7; ++i) z.gruppe(kKastenGruppe[i].name, &g_kaesten.gruppe[i].an, [&] {
            auto& gr = g_kaesten.gruppe[i];
            if (!i) z.hinweis("Seen in F5, Freelook and Freecam");
            z.farbe("Color", gr.farbe, {0xFFFFFF, 0x111111, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444});
            z.regler("Thickness", gr.dick, 1, 8, 1, 2);
            if (i < 3) { z.haken("Eye Line", gr.augen); z.haken("Look Direction", gr.blick); }
        });
        z.titel("General");
        z.haken("Through Blocks (Own Worlds and Realms)", g_kaesten.durch);
        z.regler("Range", g_kaesten.weite, 8, 64, 8, 32);
        z.farbe("Color When You Can Hit", g_kaesten.treffer, {0xEF4444, 0xFFFFFF, 0x111111, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899});
    } else if (g_offen == kWelt) {
        if (zustand(g_module[kWelt]) == Zustand::An && knopf(l, "Open Map", {x, z.y, 200, 42})) karteAuf();
        z.y += 56;
        z.titel("Control");
        z.taste("Map Key", g_weltWerte.taste, false);
        z.titel("Display");
        z.haken("Waypoints", g_weltWerte.punkte);
    } else if (g_offen == kRaus) {
        z.titel("Control");
        z.taste("Leave Key (press twice)", g_rausTaste, false);
        if (g_javaUi != packs::Stand::An) { l.text("Needs Basalt UI", x + 12, z.y + 22, false, 2, kNeben); z.y += 40; }
    } else if (g_offen == kChat) {
        if (chatBeweglich()) { z.titel("Position"); z.y += schirmMini(l, g_offen, x, z.y, b); }
        z.titel("Hide");
        z.taste("Hide or Show Key", g_chat.taste, false);
        z.hinweis("You can still open the chat and read everything");
        z.titel("Size");
        if (g_javaUi != packs::Stand::An) z.hinweis("Needs Basalt UI");  // ohne unser Pack hätten die Regler keine Wirkung
        else {
            z.regler("Width", g_chat.breite, 50, 150, 10, 100);
            z.regler("Text Size", g_chat.schrift, 50, 100, 5, 100);
            z.hinweis("Applies after a restart");
        }
    } else if (g_offen == kVsync || g_offen == kZieher || g_offen == kTausch || g_offen == kHaltText) {  // nur die Taste
    } else if (g_offen < kAussehen) {
        auto& s = g_module[g_offen].s;
        const Stil d = g_module[g_offen].standard();
        if (g_offen == kNotiz) { z.fenster("Open Notes", kNotiz); z.titel("Control"); z.taste("Open Notes Key", g_notizTaste, true); }
        if (g_offen == kOrt) {
            z.titel("Content");
            z.haken("Position", g_ortWerte.position);
            z.haken("Decimals", g_ortWerte.komma);
            z.haken("Direction", g_ortWerte.richtung);
            if (spiel::biomDa()) z.haken("Biome", g_ortWerte.biom);
            if (g_javaUi == packs::Stand::An) {  // ohne unser Pack hätte der Schalter keine Wirkung
                const bool vorher = g_ortWerte.ohneOriginal;
                z.haken("Hide Original Display", g_ortWerte.ohneOriginal);
                if (vorher != g_ortWerte.ohneOriginal) melde("Coordinates", vorher ? "Shown after a restart" : "Hidden after a restart", &g_module[kOrt].klein);
            }
        }
        if (g_offen == kUhr) {
            z.titel("Content");
            z.haken("Time", g_uhr.zeit);
            z.liste("Format", g_uhr.lang, "24 Hours", "12 Hours");
            z.haken("Play Time", g_uhr.spielzeit);
            z.haken("Seconds", g_uhr.sekunden);
        }
        if (g_offen == kEffekte) {
            z.titel("Appearance");
            z.liste("Show As", g_effektWerte.bilder, "Icons", "Text");
        }
        if (g_offen == kRuestung) {
            z.titel("Armor");
            for (int i = 0; i < 4; ++i) z.haken(kRuestungTeile[i].name, g_ruestung.teil[i]);
            z.haken("Item in Hand", g_ruestung.hand);
            z.titel("Layout");
            z.liste("Direction", g_ruestung.neben, "Side by Side", "Stacked");
            z.liste("Design", g_ruestung.feld, "Inventory Slots", "Simple");
            if (g_ruestung.neben) z.liste("Number Position", g_ruestung.wo, {"Above", "Left", "Right"});
            else z.liste("Number Position", g_ruestung.links, "Left", "Right");
            z.titel("Durability");
            int wert = g_ruestung.prozent ? 0 : g_ruestung.hoechstens ? 2 : 1;
            z.liste("Show As", wert, {"Percent", "Uses Left", "Uses Left / Maximum"}, 0);
            g_ruestung.prozent = !wert; g_ruestung.hoechstens = wert == 2;
            z.haken("No Number at 100%", g_ruestung.vollWeg);
            z.haken("Color by Durability", g_ruestung.farbig);
        }
        if (g_offen == kZaehler) {
            z.titel("Items");
            z.haken("Item in Hand", g_zaehler.hand);
            for (int i = 0; i < kGezaehltZahl; ++i) z.haken(kGezaehlt[i].name, g_zaehler.an[i]);
            z.haken("Show When You Have None", g_zaehler.null);
        }
        if (g_offen == kInfo) {
            z.titel("Content");
            z.haken("Entities", g_info.wesen);
            z.haken("Hearts", g_info.herzen);
            z.haken("Blocks", g_info.bloecke);
            z.haken("Right Tool", g_info.werkzeug);
        }
        if (g_offen == kEssen) {
            z.titel("Content");
            z.haken("Saturation", g_essen.saettigung);
            z.haken("Preview Food in Hand", g_essen.vorschau);
            z.haken("Numbers", g_essen.zahlen);
        }
        if (g_offen == kRennen) {
            z.titel("Keys");
            for (auto& u : g_umschalter) z.haken(u.name, u.wahl);
            z.haken("Show Text While On", g_umschalterZeigen);
        }
        if (g_module[g_offen].hud && g_offen != kEssen) { z.titel("Position"); z.y += schirmMini(l, g_offen, x, z.y, b); }
        z.titel("Display");
        if (g_offen != kEssen) {  // Food hat Größe und Platz von Minecrafts Hungerbalken
            z.regler("Size", s.groesse, 50, 200, 10, d.groesse);
            z.haken("Background", s.hintergrund);
            z.regler("Opacity", s.deckkraft, 0, 100, 5, d.deckkraft);
            z.regler("Corners", s.ecken, 0, 16, 1, d.ecken);
        }
        z.haken("Text Shadow", s.schatten);
        z.farbe("Text Color", s.farbe, {0xFFFFFF, 0xABABAB, 0xFFD84A, 0x10B981, 0x00B9E8, 0x4F8EFF, 0xEC4899, 0xEF4444});
    } else if (g_offen == kAussehen) {
        z.titel("Theme");
        z.themen();
        z.farbe("Accent Color", g_aus.farbe, {kThemen[g_aus.thema].akzent, 0x4F8EFF, 0x00B9E8, 0x9C5FFF, 0xEC4899, 0x10B981, 0xF97316, 0xF59E0B, 0xEF4444, 0x64748B});
        z.titel("Display");
        z.regler("Corners", g_aus.ecken, 0, 32, 1, 0);
        z.haken("Animations", g_aus.bewegung);
        z.titel("Sound");
        z.haken("Sounds", g_aus.klang);
        if (g_aus.klang) z.regler("Volume", g_aus.laut, 0, 100, 5, 40);
    } else if (g_offen == kBesatz) {
        std::string grund;
        if (!teile::geschuetzt([&] {
            if (teile::kaputtSchalter(g_einst, "trims") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
            z.geaendert |= besatz(l, x, z.y, b);
        }, grund)) {
            g_v->defekt("trims", grund);
            melde("Armor Trims", "Error, turned off", &atlas::besatz_klein);
            g_offen = -1;
            return 0;
        }
        z.y += trims::kH;
    } else if (g_offen == kHandel) {
        bool an = g_aus.handel;
        z.titel("Trades");
        z.haken("Trade Preview", an);
        if (an != g_aus.handel) { if (g_javaUi != packs::Stand::An) melde("Trade Preview", "Needs Basalt UI", &atlas::java_klein); else nachNeustart(g_aus.handel, "Trade Preview", atlas::handel_klein); }
        if (g_aus.handel) {
            auto& q = g_module[kTausch];
            const bool vorher = zustand(q) == Zustand::An;
            bool kaufen = vorher;
            z.haken("Buy Locked Trades", kaufen);
            if (kaufen != vorher) schalte(q);
            const std::string g = defektGrund(q.id);
            l.text(!g.empty() ? "Turned off: " + g : std::string("Only in your own worlds, Realms and [basalt] servers"), x + 12, z.y + 22, false, 2, kNeben);
            z.y += 40;
        }
    } else {
        z.taste("Key", g_aus.taste, false);
    }
    if (g_offen < kAussehen) { z.titel("Hotkey"); z.taste("On/Off Hotkey", g_module[g_offen].taste, true); }
    if (z.geaendert) merken();
    return z.y - y + 8;
}

// ---------- Seite „Hotkeys“ ----------
// Alle Tasten auf einmal, auch über F3 + Q
float tastenSeite(Leinwand& l, float x, float y, float b) {
    struct Zeile { std::string name; int* wert; bool leer; int modul; };
    std::vector<Zeile> alle{{"Open Menu", &g_aus.taste, false, -1}, {"Zoom", &g_zoom.taste, false, kZoom}, {"Waypoints", &g_wege.taste, true, kWege}, {"Add Waypoint Here", &g_wege.schnell, true, kWege}, {"World Map", &g_weltWerte.taste, false, kWelt}, {"Map Higher", &g_karte.hoeher, false, kKarte},
                            {"Map Lower", &g_karte.tiefer, false, kKarte}, {"Freelook", &g_frei.taste, false, kFrei}, {"Freecam", &g_flug.taste, false, kFlug}, {"F3 Screen", &g_f3.taste, false, kF3}, {"Player List", &g_liste.taste, false, kListe},
                            {"Notes", &g_notizTaste, true, kNotiz}, {"Calculator", &g_rechnerTaste, false, kRechner}, {"Quick Leave (Twice)", &g_rausTaste, false, kRaus}, {"Hide or Show Chat", &g_chat.taste, false, kChat}};
    const size_t feste = alle.size();
    for (int i = 0; i < kAnzahl; ++i) if (i != kTausch) alle.push_back({g_module[i].name, &g_module[i].taste, true, i});
    auto wirkt = [&](const Zeile& q) { return *q.wert && (q.modul < 0 || &q - alle.data() >= static_cast<std::ptrdiff_t>(feste) || zustand(g_module[q.modul]) == Zustand::An); };  // eine Taste zum Einschalten geht immer
    Zeilen z{l, x, y, b};
    auto eine = [&](const Zeile& q) {
        std::string n = q.name;
        const bool doppelt = wirkt(q) && std::any_of(alle.begin(), alle.end(), [&](const Zeile& a) { return a.wert != q.wert && *a.wert == *q.wert && wirkt(a); });
        if (doppelt) n += " (Key used twice)"; else if (*q.wert && !wirkt(q)) n += " (Module is off)";
        z.taste(n.c_str(), *q.wert, q.leer);
    };
    z.titel("Keys");
    for (size_t i = 0; i < feste; ++i) eine(alle[i]);
    z.titel("Fixed, while you hold the F3 key");
    for (auto [n, t] : {std::pair{"Chunk Borders", "G"}, {"Hitboxes", "B"}, {"This Page", "Q"}}) {
        const Rechteck r = z.naechste(n);
        mitte(l, tastenName(g_f3.taste) + " + " + t, {r.x + r.b - 254, r.y + 2, 240, 34}, false, 2, kNeben);
    }
    z.titel("Turn modules on and off");
    for (size_t i = feste; i < alle.size(); ++i) eine(alle[i]);
    if (z.geaendert) merken();
    return z.y - y + 8;
}

// ---------- Seite „Profiles“ ----------
std::string freierName(const std::string& anfang, bool gleichZaehlen) {
    for (int i = 1;; ++i) {
        const std::string ende = i == 1 && !gleichZaehlen ? "" : " " + std::to_string(i);
        const std::string t = kuerzen(anfang, kProfilNameMax - ende.size()) + ende;
        if (std::none_of(g_profile.begin(), g_profile.end(), [&](const Profil& q) { return q.name == t; })) return t;
    }
}
int profilThema(const Profil& p) {
    if (const json::Wert* a = p.client.finde("aussehen")) for (int i = 0; i < kThemenZahl; ++i) if (a->text("thema") == kThemen[i].id) return i;
    return 0;
}
std::string profilText(const Profil& p) {
    int an = 0;
    if (const json::Wert* t = p.client.finde("teile")) for (auto& q : g_module) if (const json::Wert* w = t->finde(q.id)) an += w->wahr("an");
    return std::to_string(an) + (an == 1 ? " module, " : " modules, ") + kThemen[profilThema(p)].name;
}
float profile(Leinwand& l, float x, float y) {
    constexpr float zu = 76, auf = zu + 46;  // Höhe einer Karte, ohne und mit weiteren Knöpfen
    enum { Nichts, Schalten, Umbenennen, Kopieren, Weg, Neu } tun = Nichts;
    const int zahl = static_cast<int>(g_profile.size());
    int wer = -1, mehr = g_mehr;
    const auto sichtbar = [&](const Rechteck& r) { return !g_hatFeld || (r.y < g_feld.y + g_feld.h && r.y + r.h > g_feld.y); };

    // Oben: neues Profil und was mitgespeichert wird, damit man dafür nie durch alle Profile rollen muss
    const Rechteck neu{x, y, kKarteB, zu}, mit{x + kKarteB + kAbstand, y, kKarteB, zu};
    l.platte(neu, ueber(neu) ? akz(kKarteAn) : kKarteAus, ueber(neu), !ueber(neu), ecken());
    l.flaeche({neu.x + 22, neu.y + 36, 28, 4}, kText);
    l.flaeche({neu.x + 34, neu.y + 24, 4, 28}, kText);
    l.text("New Profile", neu.x + 70, neu.y + 33, true, 2, kText);
    l.text("Starts with your current settings", neu.x + 70, neu.y + 54, true, 1, kNeben);
    if (klick(neu)) tun = Neu;
    const Farbe mf = mitDeck(kText, g_mitMinecraft ? 1 : kInhaltAus);
    l.platte(mit, g_mitMinecraft ? akz(kKarteAn) : kKarteAus, ueber(mit), !g_mitMinecraft, ecken());
    l.symbol(atlas::keys_klein, mit.x + 20, mit.y + 22, 1, mf);
    l.text("Minecraft Settings", mit.x + 70, mit.y + 33, true, 2, mf);
    l.text(g_mitMinecraft ? "On: part of every profile" : "Off: profiles only change Basalt", mit.x + 70, mit.y + 54, true, 1, mitDeck(kNeben, g_mitMinecraft ? 1 : kInhaltAus));
    if (klick(mit)) {
        std::string grund;
        profilNachfuehren(true);
        g_mitMinecraft = !g_mitMinecraft;
        if (Profil* a = g_profilAktiv.empty() ? nullptr : profilNamens(g_profilAktiv)) {
            if (g_mitMinecraft) minecraftAnwenden(*a, grund);
            else { neustart::vormerken(json::Wert::neuesObjekt(), "", grund); g_optionenOffen = false; }
        }
        profileSpeichern();
    }

    float ry = y + zu + kAbstand;
    for (int i = 0; i < zahl; ++i) {
        const bool offen = g_mehr == i;
        const Rechteck r{x + static_cast<float>(i % 2) * (kKarteB + kAbstand), ry, kKarteB, offen ? auf : zu};
        if (i % 2 || i + 1 == zahl) ry += (g_mehr >= 0 && g_mehr / 2 == i / 2 ? auf : zu) + kAbstand;
        if (!sichtbar(r)) continue;
        const Profil& p = g_profile[static_cast<size_t>(i)];
        const bool aktiv = p.name == g_profilAktiv, tippt = g_name == i;
        const Rechteck oben{r.x, r.y, r.b, zu};
        l.platte(r, aktiv ? akz(kKarteAn) : kKarteAus, aktiv || ueber(oben), !aktiv, ecken());  // an = erhaben, aus = eingedrückt, wie bei den Modulen
        const Rechteck bild{r.x + 14, r.y + 14, 48, 48}, name{r.x + 70, r.y + 10, 246, 34}, kasten{r.x + 324, r.y + 26, 24, 24}, punkte{r.x + 366, r.y + 20, 36, 36};
        const Thema& t = kThemen[profilThema(p)];
        l.platte(bild, hex(toenen(0x48494A, t)), false, false, ecken());
        l.symbol(atlas::profil_klein, bild.x + 8, bild.y + 7, 1, hex(t.akzent));
        if (tippt) l.platte(name, kGrube, true, true);
        const std::string& wort = tippt ? g_nameNeu : p.name;
        const float platz = name.b - 16, lang = l.breite(wort + (tippt ? "_" : ""), false, 2), stufe = lang > platz ? std::max(1.f, 2 * platz / lang) : 2.f;  // lange Namen werden kleiner
        if (tippt && g_nameGanz) l.flaeche({name.x + 7, name.y + 6, l.breite(wort, false, stufe) + 2, 22}, akz(.9f));
        l.text(tippt && !g_nameGanz && GetTickCount64() / 500 % 2 ? wort + "_" : wort, name.x + 8, name.y + 19 + 2 * stufe, false, stufe, kText);
        if (aktiv) l.text("Active", name.x + 8, r.y + 59, true, 1, kGut);
        l.text(profilText(p), name.x + 8 + (aktiv ? l.breite("Active", true, 1) + 10 : 0), r.y + 59, true, 1, kNeben);
        l.platte(kasten, aktiv ? akz(kKnopf) : kGrube, ueber(oben), !aktiv);
        if (aktiv) l.bild(atlas::haken, kasten.x + 4, kasten.y + 4, 1, kWeiss);
        if (knopf(l, "", punkte) || rechts(r)) mehr = offen ? -1 : i;
        for (float k = 0; k < 3; ++k) l.flaeche({punkte.x + 8 + k * 8, punkte.y + 16, 4, 4}, kText);
        if (tippt && klick(name)) g_nameGanz = false;
        if (g_name < 0 && klick(oben)) { tun = Schalten; wer = i; }  // wird gerade getippt, übernimmt der Klick nur den Namen
        if (!offen) continue;
        const float ky = r.y + zu - 4;
        if (knopf(l, "Rename", {r.x + 12, ky, 116, 36})) { tun = Umbenennen; wer = i; }
        if (knopf(l, "Duplicate", {r.x + 136, ky, 153, 36})) { tun = Kopieren; wer = i; }
        if (knopf(l, gefragt(200) ? "Sure?" : "Delete", {r.x + 297, ky, 108, 36}) && sicher(200)) { tun = Weg; wer = i; }
    }

    // Erst nach dem Zeichnen: die Liste ändert sich dabei
    if (tun != Nichts || mehr != g_mehr || m.klick) nameFertig(true);  // Klick daneben übernimmt den Namen
    if (mehr != g_mehr) { g_mehr = mehr; g_frage = 0; }
    if (tun == Nichts) return ry - y;
    if (tun != Umbenennen) g_mehr = -1;
    const auto stelle = g_profile.begin() + std::max(0, wer);
    if (tun == Schalten) { if (stelle->name == g_profilAktiv) deaktivieren(); else aktivieren(*stelle); }
    else if (tun == Umbenennen) umbenennen(wer);
    else if (tun == Kopieren) {
        profilNachfuehren(true);
        Profil k = *stelle;
        k.name = freierName(kuerzen(k.name, kProfilNameMax - 5) + " copy", false);
        g_profile.insert(stelle + 1, std::move(k));
        profileSpeichern();
        umbenennen(wer + 1);
    } else if (tun == Weg) {
        const std::string name = stelle->name;
        if (name == g_profilAktiv) deaktivieren();
        if (name == g_spielProfil) g_spielProfil.clear();
        std::erase_if(g_profile, [&](const Profil& q) { return q.name == name; });
        profileSpeichern();
    } else if (tun == Neu) {  // vorne, damit es auch bei vielen Profilen gleich zu sehen ist
        profilNachfuehren(true);
        const Profil* a = g_profilAktiv.empty() ? nullptr : profilNamens(g_profilAktiv);
        Profil neues{freierName("Profile", true), jetzigerClient(), a && g_optionenOffen ? a->minecraft : g_mitMinecraft ? neustart::optionen() : json::Wert::neuesObjekt(), g_javaUi == packs::Stand::An};
        if (!g_optionenOffen) g_spielProfil = neues.name;
        g_profilAktiv = neues.name;
        g_profile.insert(g_profile.begin(), std::move(neues));
        profileSpeichern();
        umbenennen(0);
    }
    return ry - y;
}

void zuruecksetzen() {
    if (g_offen < kAussehen) {
        g_module[g_offen].s = g_module[g_offen].standard();
        g_module[g_offen].taste = 0;
        if (g_offen == kZoom) g_zoom = {};
        if (g_offen == kOrt) g_ortWerte = {};
        if (g_offen == kEffekte) g_effektWerte = {};
        if (g_offen == kHell) g_hellStaerke = 100;
        if (g_offen == kUhr) g_uhr = {};
        if (g_offen == kKreuz) g_kreuz = {};
        if (g_offen == kRuestung) g_ruestung = {};
        if (g_offen == kZaehler) g_zaehler = {};
        if (g_offen == kWege) g_wege = {};  // die Punkte selbst bleiben
        if (g_offen == kKarte) g_karte = {};
        if (g_offen == kFrei) g_frei = {};
        if (g_offen == kF3) g_f3 = {};
        if (g_offen == kListe) g_liste = {};
        if (g_offen == kUmriss) g_umriss = {};
        if (g_offen == kShulker) g_shulkerGroesse = 100;
        if (g_offen == kFlug) g_flug = {};
        if (g_offen == kChunks) g_chunks = {};
        if (g_offen == kKaesten) g_kaesten = {};
        if (g_offen == kEssen) g_essen = {};
        if (g_offen == kWelt) g_weltWerte = {};
        if (g_offen == kRaus) g_rausTaste = VK_END;
        if (g_offen == kChat) g_chat = {};
        if (g_offen == kRechner) g_rechnerTaste = 'K';
        if (g_offen == kNotiz) g_notizTaste = 'N';  // die Notizen selbst bleiben
        if (g_offen == kIchName) g_namen = {};
        if (g_offen == kLeben) g_leben = {};
        if (g_offen == kInfo) g_info = {};
        if (g_offen == kRennen) { for (auto& u : g_umschalter) u.wahl = u.standard; g_umschalterZeigen = true; }
    }
    else if (g_offen == kAussehen) { const Aussehen alt = g_aus; g_aus = {}; g_aus.taste = alt.taste; g_aus.feuer = alt.feuer; g_aus.schild = alt.schild; g_aus.wasser = alt.wasser; g_aus.lava = alt.lava; g_aus.handel = alt.handel; g_aus.eimer = alt.eimer; g_aus.beine = alt.beine; setzeThema(0); }
    else if (g_offen == kBesatz) { for (auto& q : g_besatz) q = {}; }
    else if (g_offen == kHandel) { if (g_module[kTausch].an) schalte(g_module[kTausch]); return; }
    else { g_aus.taste = VK_RSHIFT; eingabe::menueTaste(g_aus.taste); }
    merken();
}

void kopf(Leinwand& l, Rechteck f) {
    const float ky = f.y + kKopfH / 2;
    float re = f.x + f.b - kInnen;
    l.flaeche({f.x + 2, f.y + kKopfH - 2, f.b - 4, 2}, akz(kLinie));
    // Schließen-Knopf ganz rechts, das X aus Pixeln wie die Schrift
    const Rechteck zu{re - 34, ky - 17, 34, 34};
    l.platte(zu, akz(ueber(zu) ? kKnopfHover : kKnopf), ueber(zu), false, ecken());
    kreuz(l, zu, ueber(zu) ? kWeiss : kText);
    if (klick(zu)) { geheZu(Szene::Spiel); return; }
    re -= 44;

    if (g_offen >= 0) {
        const char* n = g_offen < kAussehen ? g_module[g_offen].name : g_offen == kAussehen ? "Appearance" : g_offen == kBesatz ? "Armor Trims" : g_offen == kHandel ? "Trade Preview" : "Menu Key";
        const Rechteck z{f.x + 16, ky - 23, 40 + l.breite(n, true, 2), 46};
        l.text("<", f.x + kInnen, ky + 7, true, 2, ueber(z) ? kWeiss : kText);
        l.text(n, f.x + kInnen + 18, ky + 7, true, 2, ueber(z) ? kWeiss : kText);
        if (knopf(l, "Reset", {re - 100, ky - 20, 100, 40})) zuruecksetzen();
        re -= 112;
        if (g_offen < kAussehen) {
            const auto st = zustand(g_module[g_offen]);
            const float kb = st == Zustand::Defekt ? 160.f : 70.f;
            if (knopf(l, st == Zustand::An ? "On" : st == Zustand::Aus ? "Off" : "Try again", {re - kb, ky - 20, kb, 40})) schalte(g_module[g_offen]);
        }
        if (klick(z)) { nameFertig(true); punktNameFertig(true); notizFertig(); g_offen = -1; }
        return;
    }

    const Rechteck a{f.x + kInnen, ky - 23, 26 + l.breite("Modules", true, 2), 46}, h{a.x + a.b + 18, ky - 23, 26 + l.breite("HUD Editor", true, 2), 46};
    const bool module = g_seite != Seite::Profile && g_seite != Seite::Tasten;
    l.platte(a, akz(module ? kKnopf : ueber(a) ? kKnopfHover : kStartKnopf), module || ueber(a), false, ecken());
    mitte(l, "Modules", a, true, 2, module ? kWeiss : kText);
    if (!module && klick(a)) { geheZu(Seite::Alle); return; }
    l.platte(h, akz(ueber(h) ? kKnopfHover : kStartKnopf), ueber(h), false, ecken());
    mitte(l, "HUD Editor", h, true, 2, kText);
    const Rechteck s{re - 210, ky - 23, 210, 46};
    if (m.klick) g_sucheAktiv = ueber(s);
    klick(s);
    l.platte(s, kGrube, g_sucheAktiv || ueber(s), true, ecken());
    if (g_suche.empty() && !g_sucheAktiv) l.text("Search...", s.x + 12, s.y + 30, false, 2, kNeben);
    else {
        std::string t = g_suche;
        while (!t.empty() && l.breite(t, false, 2) > 174) { size_t i = 1; while (i < t.size() && (t[i] & 0xC0) == 0x80) ++i; t.erase(0, i); }
        l.text(t + (g_sucheAktiv && GetTickCount64() / 500 % 2 ? "_" : ""), s.x + 12, s.y + 30, false, 2, kText);
    }
    if (klick(h)) { g_editorVon = -1; geheZu(Szene::Editor); }
}

void fuss(Leinwand& l, Rechteck f) {
    const float fy = f.y + f.h - kFussH;
    l.flaeche({f.x + 2, fy, f.b - 4, 2}, akz(kLinie));
    if (g_schliessen) l.text("Closing Minecraft...", f.x + 18, fy + 30, true, 1, kText);
    else if (neustartNoetig()) {
        if (knopf(l, gefragt(1) ? "Sure? World will close" : "Restart Minecraft", {f.x + 14, fy + 7, 300, 38}) && sicher(1)) neuStarten();
    } else l.text(g_seite == Seite::Profile ? "Left click: on and off    Right click: more" : g_seite == Seite::Tasten ? "Click a key to change it" : "Left click: on and off    Right click: settings", f.x + 18, fy + 30, true, 1, kText);
    const std::string neu = updateDa();
    float re = f.x + f.b;
    if (!neu.empty()) {
        const std::string s = "Get " + neu;
        const float b = l.breite(s, true, 2) + 36;
        if (knopf(l, s, {re - 14 - b, fy + 7, b, 38})) { update::seiteOeffnen(); melde("Update " + neu, "Download page opened", &atlas::info_klein); }
        re -= b + 4;
    }
    int an = 0, defekt = 0;
    for (auto& q : g_module) an += zustand(q) == Zustand::An;
    for (auto& t : g_v->liste()) defekt += t.zustand == Zustand::Defekt;
    const std::string s = std::to_string(an) + (an == 1 ? " module on" : " modules on") + (defekt ? ", " + std::to_string(defekt) + " broken" : "") + "   Basalt " BASALT_VERSION + (g_spielVersion.empty() || !neu.empty() ? "" : "   Minecraft " + g_spielVersion);
    const float b = l.breite(s, true, 1);
    const Rechteck r{re - b - 52, fy + 8, b + 44, 36};
    l.flaeche({r.x + 8, fy + 18, 16, 16}, defekt ? kDefekt : kGut);
    l.text(s, r.x + 34, fy + 30, true, 1, kText);
}

// Inhalt mit Rollen. malen(x, oben, breite) gibt die Höhe zurück
template <class F> void rollbar(Leinwand& l, const Rechteck& in, F&& malen) {
    g_feld = in; g_hatFeld = true;
    l.schnittSetzen(in);
    static float sicht = 0, da = 1;
    static std::array<int, 3> zuletzt{0, -1, -1};
    if (const std::array jetzt{static_cast<int>(g_seite), g_offen, g_extra}; jetzt != zuletzt) { zuletzt = jetzt; da = g_aus.bewegung ? 0.f : 1.f; sicht = g_roll; }
    da = std::min(1.f, da + g_dt / kZeit);
    folge(sicht, g_roll);
    const float deck = l.deck;
    l.deck *= weich(da); l.ox = std::round((1 - weich(da)) * 28 * l.faktor);  // neuer Inhalt kommt von rechts
    const float hoch = kInnen + 12 + malen(in.x - 2 + kInnen, std::round(in.y + kInnen - sicht), kFensterB - 2 * kInnen - 10);
    g_hatFeld = false;
    l.deck = deck; l.ox = 0;
    l.schnittWeg();
    const float zuviel = std::max(0.f, hoch - in.h);
    if (in.drin(m.x, m.y)) g_roll -= m.rad * 60;
    g_roll = std::clamp(g_roll, 0.f, zuviel);
    if (zuviel > 0) {
        const float bh = in.h * in.h / hoch;
        l.flaeche({in.x + in.b - 10, in.y + 4 + (in.h - 8 - bh) * std::clamp(sicht / zuviel, 0.f, 1.f), 6, bh}, akz(.55f));
    }
}
void fenster(Leinwand& l, float B, float H) {
    const float x0 = std::round((B - (kLeisteB + kAbstand + kFensterB)) / 2), y0 = std::round((H - kFensterH) / 2);
    const Rechteck leiste{x0, y0, kLeisteB, kFensterH}, f{x0 + kLeisteB + kAbstand, y0, kFensterB, kFensterH};
    l.platte(leiste, akz(kFenster), false, false, ecken());
    l.platte(f, akz(kFenster), false, false, ecken());
    const struct { const Bild& b; const char* n; Seite s; } kategorien[]{{atlas::mods, "All", Seite::Alle}, {atlas::hud, "HUD", Seite::Hud}, {atlas::client, "Client", Seite::Client}, {atlas::palette, "Texture Packs", Seite::Packs}, {atlas::profil, "Profiles", Seite::Profile}, {atlas::keys, "Hotkeys", Seite::Tasten}};
    float y = y0 + 26;
    static float feldY = -1;  // das helle Feld rutscht zum gewählten Eintrag
    for (size_t i = 0; i < std::size(kategorien); ++i) if (g_seite == kategorien[i].s) { const float ziel = 86 * static_cast<float>(i); if (feldY < 0 || g_tMenue < .5f) feldY = ziel; folge(feldY, ziel); }
    l.platte({leiste.x + 10, y - 9 + std::round(feldY), kLeisteB - 20, 80}, akz(kKarteAn), false, false, ecken());
    for (auto& k : kategorien) {
        const Rechteck r{leiste.x + 2, y - 6, kLeisteB - 4, 74};
        const Farbe c = mitDeck(kText, std::lerp(kLeisteRuhig, 1.f, gleite(lauf(k.n, 5), g_seite == k.s || ueber(r))));
        l.symbol(k.b, leiste.x + 27, y, 1, c);
        const std::string n = k.n;
        const size_t p = n.find(' ');  // zwei Wörter stehen untereinander
        mitte(l, n.substr(0, p), {leiste.x, y + (p == std::string::npos ? 54.f : 48.f), kLeisteB, 10}, true, 1, c);
        if (p != std::string::npos) mitte(l, n.substr(p + 1), {leiste.x, y + 58, kLeisteB, 10}, true, 1, c);
        if (klick(r)) geheZu(k.s);
        y += 86;
    }
    kopf(l, f);
    fuss(l, f);
    const Rechteck in{f.x + 2, f.y + kKopfH, f.b - 4, f.h - kKopfH - kFussH};
    rollbar(l, in, [&](float x, float oben, float b) { return g_offen >= 0 ? einstellungen(l, x, oben, b) : g_seite == Seite::Profile && g_suche.empty() ? profile(l, x, oben) : g_seite == Seite::Tasten && g_suche.empty() ? tastenSeite(l, x, oben, b) : karten(l, x, oben); });
}
// Eigenes Fenster nur mit Taschenrechner, Waypoints oder Notizen, ohne Leiste und Einstellungen
void extraFenster(Leinwand& l, float B, float H) {
    const auto& q = g_module[g_extra];
    const float h = g_extra == kRechner ? kKopfH + kInnen + kRechnerH + 36 : kFensterH;
    const Rechteck f{std::round((B - kFensterB) / 2), std::round((H - h) / 2), kFensterB, h};
    l.platte(f, akz(kFenster), false, false, ecken());
    const float ky = f.y + kKopfH / 2;
    l.flaeche({f.x + 2, f.y + kKopfH - 2, f.b - 4, 2}, akz(kLinie));
    const Rechteck zu{f.x + f.b - kInnen - 34, ky - 17, 34, 34};
    l.platte(zu, akz(ueber(zu) ? kKnopfHover : kKnopf), ueber(zu), false, ecken());
    kreuz(l, zu, ueber(zu) ? kWeiss : kText);
    l.symbol(q.klein, f.x + kInnen, ky - static_cast<float>(q.klein.h) / 2, 1, kText);
    l.text(q.name, f.x + kInnen + static_cast<float>(q.klein.b) + 14, ky + 7, true, 2, kWeiss);
    if (klick(zu)) { geheZu(Szene::Spiel); return; }
    if (knopf(l, "Settings", {zu.x - 150, ky - 20, 138, 40})) { punktNameFertig(true); notizFertig(); oeffne(g_extra); return; }
    const size_t vorher = l.stuecke.size(); const float deck = l.deck;
    if (std::string warum; !teile::geschuetzt([&] { rollbar(l, {f.x + 2, f.y + kKopfH, f.b - 4, f.h - kKopfH - 2}, [&](float x, float oben, float b) { return g_extra == kRechner ? rechnerSeite(l, x, oben, b) : g_extra == kNotiz ? notizenListe(l, x, oben, b) : wegeListe(l, x, oben, b); }); }, warum)) {
        l.stuecke.resize(vorher); l.schnittWeg(); g_hatFeld = false; l.ox = 0; l.deck = deck;
        g_v->defekt(q.id, warum);
        melde(q.name, "Error, turned off", &q.klein);
        geheZu(Szene::Spiel);
    }
}

void naeher(float& v, float ziel, float dt);
void meldungZeichnen(Leinwand& l, float B, float t) {
    const float x = std::round(B - 408 + (1 - t) * 430);
    l.flaeche({x, 8, 400, 84}, grau(.07f, .72f));
    l.platte({x, 8, 400, 84}, akz(.22f), false, false, ecken());
    l.symbol(*g_meldung.bild, x + 16, 28, 1, kText);
    const float lang = l.breite(g_meldung.titel, true, 2), hat = g_meldung.an >= 0 ? 266.f : 326.f;
    l.text(g_meldung.titel, x + 64, 41, true, lang > hat ? std::max(1.f, 2 * hat / lang) : 2, kText);
    l.text(umbruch(l, g_meldung.text, 320, 1)[0], x + 64, 68, false, 2, kText);
    if (g_meldung.an >= 0) {
        if (t > .9f) naeher(g_meldung.schalter, static_cast<float>(g_meldung.an), g_dt);  // springt erst um, wenn die Meldung da ist
        schalter(l, {x + 338, 22, 48, 22}, weich(g_meldung.schalter), false);
    }
    l.flaeche({x + 12, 82, 376 * std::clamp(g_meldung.rest / g_meldung.dauer, 0.f, 1.f), 2}, kWeiss);
}

void taste(int vk) {
    if (g_taste) {
        int* ziel = std::exchange(g_taste, nullptr);
        if (vk == VK_ESCAPE || vk == VK_LWIN || vk == VK_RWIN || vk == VK_F12) return;
        if (ziel == &g_aus.taste ? vk <= VK_XBUTTON2 : vk == g_aus.taste) { melde("Hotkey", ziel == &g_aus.taste ? "Use a keyboard key" : "Already opens the menu", &atlas::keys_klein); return; }
        *ziel = vk;
        eingabe::menueTaste(g_aus.taste);
        merken();
        return;
    }
    if (g_name >= 0) {
        if (vk == VK_ESCAPE || vk == VK_RETURN) nameFertig(vk == VK_RETURN);
        else if (vk == VK_RIGHT || vk == VK_END) g_nameGanz = false;
        return;
    }
    if (g_punktName >= 0) {
        if (vk == VK_RETURN && g_punktOrt && g_punktNeu) { if (const int i = punktFertigUnd(g_punktName); i >= 0) punktUmbenennen(i); }  // nach dem Ort gleich der Name
        else if (vk == VK_ESCAPE || vk == VK_RETURN) punktNameFertig(vk == VK_RETURN);
        else if (vk == VK_RIGHT || vk == VK_END) g_nameGanz = false;
        return;
    }
    if (g_notiz >= 0) {
        auto& t = g_notizen[static_cast<size_t>(g_notiz)].text;
        auto mitten = [&](size_t i) { return i < t.size() && (t[i] & 0xC0) == 0x80; };
        if (vk == VK_ESCAPE) notizFertig();
        else if (vk == VK_HOME) g_schreib = 0;
        else if (vk == VK_END) g_schreib = t.size();
        else if (vk == VK_LEFT && g_schreib) { do --g_schreib; while (mitten(g_schreib)); }
        else if (vk == VK_RIGHT && g_schreib < t.size()) { do ++g_schreib; while (mitten(g_schreib)); }
        else if (vk == VK_DELETE && g_schreib < t.size()) { do t.erase(g_schreib, 1); while (mitten(g_schreib)); }
        return;
    }
    if (rechnerOffen()) {
        if (vk == VK_DELETE) { g_r.text.clear(); g_r.fertig = false; return; }
        if (vk == g_rechnerTaste && (vk == 'K' || vk < '0' || (vk > 'Z' && vk < VK_NUMPAD0) || (vk > VK_DIVIDE && vk < VK_OEM_1))) { geheZu(Szene::Spiel); return; }  // Tasten zum Tippen schließen nicht
    }
    if (g_szene == Szene::Menue && ((g_extra == kWege && vk == g_wege.taste) || (g_extra == kNotiz && vk == g_notizTaste))) { geheZu(Szene::Spiel); return; }
    if (g_szene == Szene::Karte && vk == g_weltWerte.taste) { geheZu(Szene::Spiel); return; }
    if (g_szene == Szene::Karte && (vk == g_karte.hoeher || vk == g_karte.tiefer)) { wkHoehe(vk == g_karte.hoeher ? 1 : -1); return; }
    if (vk != VK_ESCAPE) return;
    if (g_szene == Szene::Editor) editorZu();
    else if (g_szene == Szene::Karte) geheZu(Szene::Spiel);
    else if (g_extra >= 0) extraZu();
    else if (g_offen >= 0) g_offen = -1;
    else if (g_mehr >= 0) g_mehr = -1;
    else if (!g_suche.empty()) g_suche.clear();
    else geheZu(Szene::Spiel);
}
void buchstabe(int c) {
    if (g_notiz >= 0) {
        auto& t = g_notizen[static_cast<size_t>(g_notiz)].text;
        if (c == 8) { if (g_schreib) { size_t n = g_schreib; do --n; while (n && (t[n] & 0xC0) == 0x80); t.erase(n, g_schreib - n); g_schreib = n; } return; }
        std::string z;
        if (c == 13) z = "\n";
        else if (c >= 32 && c < 127) z = std::string(1, static_cast<char>(c));
        else if (c >= 160 && c < 0x800) { z += static_cast<char>(0xC0 | c >> 6); z += static_cast<char>(0x80 | (c & 63)); }
        if (t.size() + z.size() <= kNotizMax) { t.insert(g_schreib, z); g_schreib += z.size(); }
        return;
    }
    if (rechnerOffen() && !g_taste) { rechnerBuchstabe(c); return; }
    if ((g_szene != Szene::Menue && !(g_szene == Szene::Karte && g_punktName >= 0)) || (!tippt() && (!g_sucheAktiv || g_offen >= 0))) return;
    std::string& ziel = tippt() ? g_nameNeu : g_suche;
    if (tippt() && g_nameGanz && (c == 8 || (c >= 32 && c < 0x800))) { ziel.clear(); g_nameGanz = false; }
    if (c == 8) {
        while (!ziel.empty()) { const char w = ziel.back(); ziel.pop_back(); if ((w & 0xC0) != 0x80) break; }
    } else if (c >= 32 && c < 0x800 && ziel.size() < (g_punktName >= 0 && g_punktOrt ? 26u : g_name >= 0 ? kProfilNameMax : tippt() ? kNameMax : 40u)) {
        if (c < 128) ziel += static_cast<char>(c);
        else { ziel += static_cast<char>(0xC0 | c >> 6); ziel += static_cast<char>(0x80 | (c & 63)); }
    }
}
// ---------- Beim Spielen: Hotkeys, Zoom, Fullbright ----------
// Freecam zeigt mehr, als man sonst sieht. Auf fremden Servern hält sie deshalb an Blöcken an und bleibt in der Nähe, es sei denn, der Besitzer schreibt [freecam] in den Namen der Welt
void flugSchalten() {
    if (g_flugAn) { g_flugAn = false; return; }
    welt::Blick b;
    if (!welt::blick(b)) return;
    const auto [name, eigen, realm, frei] = erlaubnis(b, "[freecam]");
    dateien::log(dateien::datenOrdner(), std::string("Freecam ") + (frei ? "erlaubt" : "nur mit Kollision") + ": Welt \"" + b.welt + "\", [freecam] im Namen " + (name ? "ja" : "nein") + ", eigene Welt " + (eigen ? "ja" : "nein") + ", Realm " + (b.realm < 0 ? "nicht erkennbar" : b.realm ? "ja" : "nein"));
    g_flugDurch = eigen || realm || (name && g_flug.durch);
    g_flugWeit = frei;
    g_flugAn = true;
    melde("Freecam", !g_flugHinweis ? "Only if the owner agrees" : frei ? "Same key to go back" : "Stops at blocks here", &atlas::flug_klein);
    if (!g_flugHinweis) { g_flugHinweis = true; merken(); }
}
void flugWerte() {
    if (!g_flugAn) { spiel::freecam({}); return; }
    auto richtung = [](int plus, int minus) { return static_cast<float>(eingabe::unten(plus)) - static_cast<float>(eingabe::unten(minus)); };
    spiel::Flug f{true, !g_flugDurch, g_flug.selbst, richtung('D', 'A'), richtung(VK_SPACE, VK_LSHIFT), richtung('W', 'S'), static_cast<float>(g_flug.tempo), g_flugWeit ? 1e6f : static_cast<float>(g_flug.weite)};
    if (eingabe::unten(VK_LCONTROL)) f.tempo *= 2;
    spiel::freecam(f);
}
void spielTaste(int vk, bool runter) {  // vk 0 = Fenster verlassen, alles losgelassen
    // F3 halten und G, B oder Q dazu. Deshalb schaltet F3 allein erst beim Loslassen
    static bool f3Unten = false, kombi = false;
    if (f3Unten && runter && (vk == 'G' || vk == 'B') && vk != g_f3.taste) { kombi = true; schalte(g_module[vk == 'G' ? kChunks : kKaesten]); return; }
    if (f3Unten && runter && vk == 'Q' && vk != g_f3.taste) { f3Unten = false; geheZu(Seite::Tasten); return; }  // das Loslassen von F3 bekommt schon das Menü
    if (runter && vk == g_f3.taste) { f3Unten = true; kombi = false; }
    if (!runter && (!vk || vk == g_f3.taste)) {
        if (vk && f3Unten && !kombi && zustand(g_module[kF3]) == Zustand::An) g_f3An = !g_f3An;
        f3Unten = false;
    }
    if (zustand(g_module[kZoom]) == Zustand::An) {
        if (runter && vk == g_zoom.taste) {
            g_zoomt = g_zoom.halten || !g_zoomt;
            g_zoomZiel = static_cast<float>(g_zoom.staerke);
        } else if (!runter && (!vk || (vk == g_zoom.taste && g_zoom.halten))) g_zoomt = false;
    }
    if (zustand(g_module[kFrei]) == Zustand::An) {
        if (runter && vk == g_frei.taste) g_freiAn = g_frei.halten || !g_freiAn;
        else if (!runter && (!vk || (vk == g_frei.taste && g_frei.halten))) g_freiAn = false;
    }
    if (!vk) g_flugAn = false;
    if (runter && vk == g_flug.taste && zustand(g_module[kFlug]) == Zustand::An) flugSchalten();
    if (vk == g_liste.taste || !vk) g_listeAn = runter;
    if (runter && vk && g_karte.ebene && (vk == g_karte.hoeher || vk == g_karte.tiefer) && zustand(g_module[kKarte]) == Zustand::An) { g_karte.versatz = std::clamp(g_karte.versatz + (vk == g_karte.hoeher ? 1 : -1), -64, 64); merken(); }
    if (runter && vk && vk == g_wege.taste && zustand(g_module[kWege]) == Zustand::An) { extraAuf(kWege, false); return; }
    if (runter && vk && vk == g_wege.schnell && zustand(g_module[kWege]) == Zustand::An) punktHinzu();
    if (runter && vk == g_weltWerte.taste && zustand(g_module[kWelt]) == Zustand::An) { karteAuf(); return; }
    if (runter && vk && vk == g_notizTaste && zustand(g_module[kNotiz]) == Zustand::An) { extraAuf(kNotiz, false); return; }
    if (runter && vk == g_rechnerTaste && zustand(g_module[kRechner]) == Zustand::An) { extraAuf(kRechner, false); return; }
    if (runter && vk == g_chat.taste && zustand(g_module[kChat]) == Zustand::An) {
        g_chatWeg = !g_chatWeg;
        melde("Chat", g_chatWeg ? "Hidden, " + tastenName(g_chat.taste) + " shows it again" : "Shown", &atlas::chat_klein, !g_chatWeg);
    }
    if (runter && vk == g_rausTaste && zustand(g_module[kRaus]) == Zustand::An) rausTaste();
    if (runter) for (auto& q : g_module) if (vk == q.taste) schalte(q);
}
// Taste aus Minecrafts Einstellungen. Die Datei schreibt Minecraft, sobald man dort etwas ändert
void umschalterLesen() {
    std::string s;
    const std::wstring p = packs::optionenDatei();
    static constexpr const char* kTasten[]{"key.sprint", "key.sneak", "key.attack", "key.use"};
    static constexpr int kStandard[]{VK_CONTROL, VK_SHIFT, VK_LBUTTON, VK_RBUTTON};
    std::string wert[eingabe::kHalten], voll[eingabe::kHalten];
    bool ganz = false, selbst = false;
    if (!p.empty() && dateien::lesen(p, s)) neustart::zeilen(s, [&](const std::string& k, size_t a, size_t n) {
        const std::string w = s.substr(a, n);
        if (k == "gfx_guiscale_offset") g_guiVersatz = std::clamp(std::atoi(w.c_str()), -8, 0);
        else if (k == "ctrl_fullkeyboardgameplay") ganz = w == "1";
        else if (k == "ctrl_togglecrouch_mouse") selbst = w == "1";
        else if (k.starts_with("keyboard_type_") && k.size() > 20 && k[15] == '_') for (int i = 0; i < eingabe::kHalten; ++i) if (k.compare(16, std::string::npos, kTasten[i]) == 0) (k[14] == '1' ? voll : wert)[i] = w;
    });
    for (int i = 0; i < eingabe::kHalten; ++i) {
        const std::string& w = ganz ? voll[i] : wert[i];
        const bool zahl = !w.empty() && w.size() < 4 && w.find_first_not_of("0123456789") == std::string::npos;
        const int vk = w.empty() ? kStandard[i] : i > 1 && w == "-99" ? VK_LBUTTON : i > 1 && w == "-98" ? VK_RBUTTON : zahl ? std::atoi(w.c_str()) : 0;
        auto& u = g_umschalter[i];
        u.grund = i == 1 && selbst ? "Already turned on in Minecraft's settings" : i > 1 && (vk == VK_LBUTTON || vk == VK_RBUTTON) ? "" : vk <= VK_XBUTTON2 || vk > 254 || vk == VK_MENU ? "Use a keyboard key in Minecraft's settings" : "";
        u.taste = u.grund.empty() ? vk : 0;
    }
}
// Der eigene Name im Spiel, für die Figur im Launcher: spielername.json, je Minecraft-Konto. Wird nirgendwohin gesendet
bool nameMerken() {
    static ULONGLONG naechste = 0;
    if (GetTickCount64() < naechste) return false;
    naechste = GetTickCount64() + 1000;
    std::vector<welt::Mitspieler> n;
    std::string grund;
    if (!teile::geschuetzt([&] { if (!welt::spieler(n)) n.clear(); }, grund)) return true;  // Liste nicht lesbar: im Launcher bleibt der Xbox-Name
    const auto ich = std::find_if(n.begin(), n.end(), [](const auto& q) { return q.selbst; });
    const std::string name = ich == n.end() ? "" : ohneFarben(ich->name), konto = neustart::konto(packs::optionenDatei());
    if (name.empty() || konto.empty()) return false;
    const std::wstring datei = dateien::datenOrdner() + L"\\spielername.json";
    json::Wert w;
    if (!dateien::jsonLesen(datei, w) || w.art != json::Wert::Objekt) w = json::Wert::neuesObjekt();
    if (w.text(konto) != name) { w[konto] = json::Wert(name); dateien::jsonSchreiben(datei, w); }
    return true;
}
void spielWerte(const Leinwand& l, float dt) {
    static bool lief = false, gelesen = false, nameGemerkt = false;
    const bool laeuft = eingabe::steuert();
    if (!gelesen || (laeuft && !lief)) { umschalterLesen(); gelesen = true; }  // zurück im Spiel: vielleicht kommt man aus den Einstellungen
    lief = laeuft;
    for (int i = 0; i < eingabe::kHalten; ++i) eingabe::halten(i, !g_alleAus && g_umschalter[i].wahl && zustand(g_module[kRennen]) == Zustand::An ? g_umschalter[i].taste : 0);
    if (g_alleAus || zustand(g_module[kZoom]) != Zustand::An || !eingabe::steuert()) g_zoomt = false;
    const float ziel = g_zoomt ? g_zoomZiel : 1;
    if (g_zoom.weich) g_zoomJetzt = std::exp(std::lerp(std::log(g_zoomJetzt), std::log(ziel), 1 - std::exp(-dt * kZoomTempo)));
    else g_zoomJetzt = ziel;
    if (std::abs(g_zoomJetzt / ziel - 1) < .002f) g_zoomJetzt = ziel;
    spiel::zoom(g_zoomJetzt);
    eingabe::radFuerUns(g_zoomt, g_zoom.ruhig ? 1 / g_zoomJetzt : 1);
    g_kreuzTrifft = kreuzTrifft();
    spiel::kreuzWeg(kreuzDran() && (g_kreuz.art || g_kreuzTrifft));
    auto an = [](int nr) { return !g_alleAus && zustand(g_module[nr]) == Zustand::An; };
    const bool rechnet = rechnerOffen() && an(kRechner);
    welt::an(welt::Items, rechnet || g_leeren.an || an(kRuestung) || an(kZaehler) || (an(kEssen) && g_essen.vorschau) || (an(kInfo) && g_info.bloecke && g_info.werkzeug));
    welt::an(welt::Werte, an(kEssen));
    const bool aussen = spiel::ansicht() > 0 || spiel::freelookLaeuft() || g_flugAn, name = an(kIchName) && aussen, mitWesen = an(kInfo) && g_info.wesen, kreuzt = kreuzTrifftAn();
    welt::kaestenWerte(std::max({2, an(kKaesten) ? g_kaesten.weite : 0, an(kLeben) ? g_leben.weite : 0, mitWesen || kreuzt ? 8 : 0}), (an(kKaesten) && g_kaesten.dinge()) || mitWesen || kreuzt, aussen);  // aus der eigenen Sicht stünde man mitten darin
    welt::an(welt::Wesen, an(kKaesten) || an(kLeben) || mitWesen || name || kreuzt);
    welt::an(welt::Leben, an(kLeben) || (mitWesen && g_info.herzen));
    welt::an(welt::Name, mitWesen);
    if (!nameGemerkt && laeuft) nameGemerkt = nameMerken();
    welt::an(welt::Rolle, name || !nameGemerkt || (g_listeAn && an(kListe) && g_liste.rollen));  // erst damit ist klar, wer man selbst ist
    overlay::ohneVsync(an(kVsync));
    eingabe::ziehKlicks(an(kZieher) ? 13 * guiGroesse(l.bildB, l.bildH) : 0);  // ein Feld ist 18 groß
    eingabe::kombiTaste(g_alleAus ? 0 : g_f3.taste);
    welt::an(welt::Effekte, an(kEffekte));
    if (!laeuft || !an(kFlug)) g_flugAn = false;
    if (g_flugAn) g_freiAn = false;
    flugWerte();
    eingabe::schweben(g_flugAn);
    if (!laeuft) g_freiAn = g_listeAn = false;
    spiel::freelook(g_freiAn && an(kFrei));
    const bool f3 = g_f3An && an(kF3);
    welt::an(welt::Sicht, rechnet || an(kWege) || an(kKarte) || an(kUmriss) || an(kFlug) || an(kChunks) || an(kKaesten) || an(kLeben) || an(kInfo) || name || kreuzt || an(kWelt) || an(kTausch) || f3);
    welt::an(welt::Ziel, an(kUmriss) || f3 || (an(kInfo) && g_info.bloecke));
    welt::an(welt::Liste, name || mitWesen || !nameGemerkt || (g_listeAn && an(kListe)));
    welt::an(welt::Karte, an(kKarte) || an(kWelt));
    weltkarte::an(an(kWelt));
    spiel::helligkeit(!g_alleAus && zustand(g_module[kHell]) == Zustand::An ? 1 + kHellMax * static_cast<float>(g_hellStaerke) / 100 : 0);
}
void naeher(float& v, float ziel, float dt) {
    const float d = g_aus.bewegung ? dt / kZeit : 10;
    v = v < ziel ? std::min(ziel, v + d) : std::max(ziel, v - d);
}

// Einstellungen in die Variablen, beim Start und beim Laden eines Profils
void einlesen(const json::Wert& e) {
    const json::Wert* t = e.finde("teile");
    for (auto& q : g_module) {
        q.s = q.standard();
        const json::Wert* w = t ? t->finde(q.id) : nullptr;
        if (!w) continue;
        q.an = w->wahr("an", q.an);
        q.taste = std::clamp(w->zahl("taste"), 0, 254);
        q.s.groesse = std::clamp(w->zahl("groesse", 100), 50, 200);
        q.s.ecken = std::clamp(w->zahl("ecken", 0), 0, 16);
        q.s.deckkraft = std::clamp(w->zahl("deckkraft", q.s.deckkraft), 0, 100);
        q.s.hintergrund = w->wahr("hintergrund", q.s.hintergrund);
        q.s.schatten = w->wahr("schatten", true);
        q.s.farbe = static_cast<unsigned>(w->zahl("farbe", 0xFFFFFF)) & 0xFFFFFF;
        q.s.x = static_cast<float>(w->zahl("x", static_cast<int>(q.s.x)));
        q.s.y = static_cast<float>(w->zahl("y", static_cast<int>(q.s.y)));
    }
    if (auto* w = t ? t->finde("zoom") : nullptr) {
        g_zoom.taste = std::clamp(w->zahl("zoomtaste", 'C'), 1, 254);
        g_zoom.staerke = std::clamp(w->zahl("staerke", 4), 2, 20);
        g_zoom.halten = w->wahr("halten", true);
        g_zoom.weich = w->wahr("weich", true);
        g_zoom.ruhig = w->wahr("ruhig", true);
    }
    if (auto* w = t ? t->finde("coordinates") : nullptr) g_ortWerte = {w->wahr("position", true), w->wahr("richtung", true), w->wahr("biom", true), w->wahr("komma"), w->wahr("ohneOriginal")};
    g_effektWerte = {};
    if (auto* w = t ? t->finde("effects") : nullptr) g_effektWerte = {w->wahr("bilder")};
    if (auto* w = t ? t->finde("fullbright") : nullptr) g_hellStaerke = std::clamp(w->zahl("staerke", 100), 10, 100);
    if (auto* w = t ? t->finde("update") : nullptr) g_update = w->wahr("an", true);
    if (auto* w = t ? t->finde("playscreen") : nullptr) { g_spielen = w->wahr("an", true); g_ohneWerbung = w->wahr("ohneWerbung", true); }
    g_uhr = {};
    if (auto* w = t ? t->finde("clock") : nullptr) {
        g_uhr = {w->wahr("zeit", true), w->wahr("lang", true), w->wahr("sekunden"), w->wahr("spielzeit", true)};
    }
    const json::Wert* tk = t ? t->finde("togglekeys") : nullptr;
    for (auto& u : g_umschalter) u.wahl = tk ? tk->wahr(u.id, u.standard) : u.standard;
    g_umschalterZeigen = !tk || tk->wahr("zeigen", true);
    if (const json::Wert *re = !tk && t ? t->finde("sprint") : nullptr, *sc = !tk && t ? t->finde("sneak") : nullptr; re || sc) {  // bis 1.0.13 zwei Module
        const bool r1 = re && re->wahr("an"), s1 = sc && sc->wahr("an");
        auto& q = g_module[kRennen];
        q.an = r1 || s1;
        if (q.an) { g_umschalter[0].wahl = r1; g_umschalter[1].wahl = s1; }
        if (const json::Wert* w = r1 || !sc ? re : sc) { q.taste = std::clamp(w->zahl("taste"), 0, 254); g_umschalterZeigen = w->wahr("zeigen", true); q.s.x = static_cast<float>(w->zahl("x", static_cast<int>(q.s.x))); q.s.y = static_cast<float>(w->zahl("y", static_cast<int>(q.s.y))); }
    }
    g_namen = {}; g_leben = {};
    if (auto* w = t ? t->finde("ownname") : nullptr) g_namen = {std::clamp(w->zahl("groesse", 100), 50, 200), std::clamp(w->zahl("art"), 0, 2), w->wahr("hinten", true), static_cast<unsigned>(w->zahl("farbe", 0xFFFFFF)) & 0xFFFFFF};
    if (auto* w = t ? t->finde("health") : nullptr) g_leben = {std::clamp(w->zahl("art"), 0, 2), std::clamp(w->zahl("weite", 32), 8, 64), std::clamp(w->zahl("groesse", 100), 50, 200), w->wahr("spieler", true), w->wahr("mobs", true), w->wahr("selbst", true), w->wahr("nachLeben", true),
        static_cast<unsigned>(w->zahl("farbe", 0xEF4444)) & 0xFFFFFF, static_cast<unsigned>(w->zahl("voll", 0x5FD35F)) & 0xFFFFFF, static_cast<unsigned>(w->zahl("halb", 0xFFD84A)) & 0xFFFFFF, static_cast<unsigned>(w->zahl("leer", 0xEF4444)) & 0xFFFFFF};
    g_info = {};
    if (auto* w = t ? t->finde("infobox") : nullptr) g_info = {w->wahr("wesen", true), w->wahr("herzen", true), w->wahr("bloecke", true), w->wahr("werkzeug", true)};
    g_ruestung = {}; g_zaehler = {}; g_wege = {}; g_karte = {};
    if (auto* w = t ? t->finde("armor") : nullptr) g_ruestung = {{w->wahr("helm", true), w->wahr("brust", true), w->wahr("beine", true), w->wahr("schuhe", true)}, w->wahr("hand", true), w->wahr("prozent", true), w->wahr("hoechstens"), w->wahr("farbig", true), w->wahr("neben", true), w->wahr("feld", true), w->wahr("vollWeg", true), w->wahr("links"), std::clamp(static_cast<int>(w->zahl("wo", 0)), 0, 2)};
    if (auto* w = t ? t->finde("itemcounter") : nullptr) {
        g_zaehler.hand = w->wahr("hand", true); g_zaehler.null = w->wahr("null");
        for (int i = 0; i < kGezaehltZahl; ++i) g_zaehler.an[i] = w->wahr(kGezaehlt[i].id, kGezaehlt[i].standard);
    }
    if (auto* w = t ? t->finde("waypoints") : nullptr)
        g_wege = {std::clamp(w->zahl("neutaste", 'J'), 0, 254), std::clamp(w->zahl("schnelltaste"), 0, 254), std::clamp(w->zahl("groesse", 100), 50, 200), std::clamp(w->zahl("weit"), 0, 5000), w->wahr("name", true), w->wahr("entfernung", true)};
    if (auto* w = t ? t->finde("minimap") : nullptr) g_karte = {w->wahr("rund"), w->wahr("drehen"), w->wahr("ort", true), w->wahr("punkte", true), std::clamp(w->zahl("bloecke", 48), 24, 96), w->wahr("ebene"), std::clamp(w->zahl("versatz"), -64, 64), w->zahl("hoeher", VK_PRIOR), w->zahl("tiefer", VK_NEXT)};
    g_flug = {}; g_flugAn = g_flugHinweis = false;
    if (auto* w = t ? t->finde("freecam") : nullptr) g_flugHinweis = w->wahr("hinweis", false), g_flug = {std::clamp(w->zahl("flugtaste", 'G'), 1, 254), std::clamp(w->zahl("tempo", 10), 2, 40), std::clamp(w->zahl("weite", 48), 16, 96), w->wahr("durch"), w->wahr("selbst", true)};
    g_frei = {}; g_f3 = {}; g_liste = {}; g_umriss = {}; g_shulkerGroesse = 100;
    if (auto* w = t ? t->finde("freelook") : nullptr) g_frei = {std::clamp(w->zahl("blicktaste", 'V'), 1, 254), w->wahr("halten", true)};
    if (auto* w = t ? t->finde("f3") : nullptr) g_f3 = {std::clamp(w->zahl("zeigtaste", VK_F3), 1, 254), std::clamp(w->zahl("groesse", 100), 50, 200), w->wahr("allein", true)};
    if (auto* w = t ? t->finde("playerlist") : nullptr) g_liste = {std::clamp(w->zahl("zeigtaste", VK_TAB), 1, 254), std::clamp(w->zahl("groesse", 100), 50, 200), w->wahr("zahl", true), w->wahr("rollen", true)};
    if (auto* w = t ? t->finde("playerlist") : nullptr) g_liste.welt = w->wahr("welt", true);
    if (auto* w = t ? t->finde("playerlist") : nullptr) for (int i = 0; i < 4; ++i) g_liste.farbe[i] = static_cast<unsigned>(w->zahl(kRollen[i].id, static_cast<int>(kRollen[i].farbe))) & 0xFFFFFF;
    if (std::equal(std::begin(kRollenAlt), std::end(kRollenAlt), g_liste.farbe)) for (int i = 0; i < 4; ++i) g_liste.farbe[i] = kRollen[i].farbe;
    if (auto* w = t ? t->finde("outline") : nullptr) g_umriss = {std::clamp(w->zahl("dick", 3), 1, 10), std::clamp(w->zahl("deckkraft", 100), 10, 100), static_cast<unsigned>(w->zahl("farbe", 0xFFFFFF)) & 0xFFFFFF, w->wahr("regenbogen"), std::clamp(w->zahl("tempo", 5), 1, 20)};
    if (auto* w = t ? t->finde("shulker") : nullptr) g_shulkerGroesse = std::clamp(w->zahl("groesse", 100), 50, 150);
    g_chunks = {}; g_kaesten = {}; g_essen = {};
    if (auto* w = t ? t->finde("chunks") : nullptr) g_chunks = {w->wahr("gitter", true), w->wahr("nachbarn", true), w->wahr("unten"), std::clamp(w->zahl("dick", 2), 1, 8), static_cast<unsigned>(w->zahl("farbe", 0xFFD84A)) & 0xFFFFFF};
    if (auto* w = t ? t->finde("hitboxes") : nullptr) {
        g_kaesten.weite = std::clamp(w->zahl("weite", 32), 8, 64); g_kaesten.durch = w->wahr("durch");
        g_kaesten.treffer = static_cast<unsigned>(w->zahl("treffer", 0xEF4444)) & 0xFFFFFF;
        for (int i = 0; i < 7; ++i) {  // Älteres übernehmen: bis 2.0.2 galten Farbe und Dicke für alle, danach gab es drei Gruppen
            const auto* gr = w->finde(kKastenGruppe[i].id);
            const bool selbst = !i && !gr;
            if (!gr && (!i || i > 3)) gr = w->finde(kKastenGruppe[i ? 3 : 1].id);
            const int dick = w->zahl("dick", 2), farbe = w->zahl("farbe", 0xFFFFFF);
            g_kaesten.gruppe[i] = {selbst ? w->wahr("eigene", true) : gr ? gr->wahr("an", true) : i < 3 || w->wahr("alle", true), std::clamp(gr ? gr->zahl("dick", dick) : dick, 1, 8), static_cast<unsigned>(gr ? gr->zahl("farbe", farbe) : farbe) & 0xFFFFFF,
                                   gr ? gr->wahr("augen", w->wahr("augen", true)) : w->wahr("augen", true), gr ? gr->wahr("blick", w->wahr("blick", true)) : w->wahr("blick", true)};
        }
    }
    if (auto* w = t ? t->finde("food") : nullptr) g_essen = {w->wahr("saettigung", true), w->wahr("vorschau", true), w->wahr("zahlen")};
    g_weltWerte = {}; g_notizTaste = 'N'; g_rausTaste = VK_END; g_rechnerTaste = 'K';
    if (auto* w = t ? t->finde("calculator") : nullptr) g_rechnerTaste = std::clamp(w->zahl("rechnertaste", 'K'), 1, 254);
    if (auto* w = t ? t->finde("quickleave") : nullptr) g_rausTaste = std::clamp(w->zahl("raustaste", VK_END), 1, 254);
    g_chat = {};
    if (auto* w = t ? t->finde("chat") : nullptr) g_chat = {std::clamp(w->zahl("chattaste", 'H'), 1, 254), std::clamp(w->zahl("breite", 100), 50, 150), std::clamp(w->zahl("schrift", 100), 50, 100)};
    if (auto* w = t ? t->finde("worldmap") : nullptr) g_weltWerte = {std::clamp(w->zahl("kartentaste", 'M'), 1, 254), w->wahr("punkte", true)};
    if (auto* w = t ? t->finde("notes") : nullptr) g_notizTaste = std::clamp(w->zahl("notiztaste", 'N'), 0, 254);
    for (int i = 0; i < 4; ++i) {
        g_besatz[i] = {};
        const json::Wert* w = t ? t->finde("trims") : nullptr;
        if (const int z = w ? w->zahl(kRuestungTeile[i].id, -1) : -1; z >= 0) g_besatz[i] = {std::min(z / 10000, i ? trims::kMaterialien - 2 : trims::kMaterialien - 1), std::min(z / 100 % 100, trims::kMusterZahl - 1), std::min(z % 100, trims::kFarben - 1)};
    }
    g_kreuz = {};
    if (auto* w = t ? t->finde("crosshair") : nullptr) {
        g_kreuz.groesse = std::clamp(w->zahl("groesse", 3), 1, 8);
        g_kreuz.deckkraft = std::clamp(w->zahl("deckkraft", 100), 10, 100);
        g_kreuz.rand = w->wahr("rand", true);
        g_kreuz.farbe = static_cast<unsigned>(w->zahl("farbe", 0xFFFFFF)) & 0xFFFFFF;
        g_kreuz.art = std::clamp(w->zahl("art", w->wahr("durchsichtig") ? 1 : 2), 0, 2);
        g_kreuz.treffer = w->wahr("treffer");
        g_kreuz.trefferDurch = w->wahr("trefferdurchsichtig");
        g_kreuz.trefferFarbe = static_cast<unsigned>(w->zahl("trefferfarbe", 0xEF4444)) & 0xFFFFFF;
        const std::string p = w->text("form");
        if (p.size() == 4 * kPunkte && p.find_first_not_of("0123456789abcdef") == std::string::npos)
            for (size_t i = 0; i < kPunkte; ++i) g_kreuz.form[i] = static_cast<unsigned short>(std::strtoul(p.substr(4 * i, 4).c_str(), nullptr, 16) & ((1 << kPunkte) - 1));
    }
    g_serverSicher = e.wahr("serverSicher");
    g_meldungen = std::clamp(e.zahl("meldungen"), -45, 45);
    if (auto* w = e.finde("aussehen")) {
        g_aus.farbe = static_cast<unsigned>(w->zahl("farbe", kAkzent)) & 0xFFFFFF;
        g_aus.ecken = std::clamp(w->zahl("ecken"), 0, 32);
        g_aus.bewegung = w->wahr("bewegung", true);
        g_aus.klang = w->wahr("klang", true);
        g_aus.laut = std::clamp(w->zahl("laut", 40), 0, 100);
        g_aus.feuer = w->wahr("feuer");
        g_aus.schild = w->wahr("schild");
        g_aus.beine = w->wahr("beine", true);
        g_aus.wasser = w->wahr("wasser");
        g_aus.lava = w->wahr("lava");
        g_aus.handel = w->wahr("handel", true);
        g_aus.eimer = w->wahr("eimer", true);
        g_aus.taste = std::clamp(w->zahl("taste", VK_RSHIFT), 1, 254);
        g_aus.thema = 0;
        for (int i = 0; i < kThemenZahl; ++i) if (w->text("thema") == kThemen[i].id) g_aus.thema = i;
    }
    eingabe::menueTaste(g_aus.taste);
    for (auto& q : g_module) if (q.riskant && g_serverSicher) q.an = false;
}

}  // namespace

void einrichten(teile::Verwaltung* v, json::Wert& e, const std::string& spielVersion) {
    g_spielVersion = spielVersion == "unbekannt" ? "" : spielVersion;
    g_v = v;
    g_spielStart = GetTickCount64();
    profileLaden();
    wegeLaden();
    notizenLaden();
    // Einstellungen neu angelegt (gelöscht oder beschädigt): vom aktiven Profil nehmen statt es mit Anfangswerten zu überschreiben
    if (const Profil* p = !e.finde("aussehen") && !g_profilAktiv.empty() ? profilNamens(g_profilAktiv) : nullptr) for (auto& [k, v2] : p->client.objekt) e[k] = v2;
    einlesen(e);
    std::string von;
    json::Wert aufgehoben;
    if (neustart::nachtrag(von, aufgehoben)) if (Profil* p = profilNamens(von)) p->minecraft = aufgehoben;
    von.clear();
    const bool fehlt = neustart::aufraeumen(von);  // dann gehören die jetzigen Minecraft-Einstellungen noch zum vorigen Profil
    g_spielProfil = fehlt ? von : g_profilAktiv;
    g_javaUi = packs::stand();
    wuenscheImPack();  // auch nach einer frischen Installation des Packs
    g_beimStart = neustartStand();
    if (g_javaUi == packs::Stand::An) {
        // Pack frisch installiert oder aktualisiert: Bilder des gewählten Themas wieder hineinlegen. Minecraft liest sie erst danach
        const Thema& t = kThemen[g_aus.thema];
        std::string grund;
        if (packs::thema() != t.id && !packs::schalten(true, t.id, grund)) dateien::log(dateien::datenOrdner(), "Farbthema nicht ins Pack übernommen: " + grund);
        g_beimStart.packThema = t.id;
        g_marken[0] = t.marke; g_marken[1] = t.markeDunkel;
    }
    // Neue Module stehen noch nicht in der Datei: eigener Anfangswert statt immer "an"
    for (auto& q : g_module) {
        e["teile"][q.id]["an"] = json::Wert(q.an);
    }
    e["teile"]["update"]["an"] = json::Wert(g_update);
    e["teile"]["trims"]["an"] = json::Wert(true);  // ist eine Seite im Menü, kein Schalter
    e["teile"]["playscreen"]["an"] = json::Wert(g_spielen);
    e["teile"]["playscreen"]["ohneWerbung"] = json::Wert(g_ohneWerbung);
    g_einst = e;
    profilNachfuehren(true);
    if (Profil* p = fehlt && !g_profilAktiv.empty() ? profilNamens(g_profilAktiv) : nullptr) { std::string grund; minecraftAnwenden(*p, grund); }
}
void bereit() { g_bereit = true; }
bool zuSpeichern(json::Wert& aus) {
    if (!g_neu.exchange(false)) return false;
    aus = kopie();
    return true;
}

bool zeichne(Leinwand& l) {
    if (!g_bereit) { l.flaeche({0, 0, 1, 1}, {}); return false; }  // unsichtbare Probebilder beim Start
    if (teile::kaputtSchalter(g_einst, "overlay") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
    std::unique_lock teileSperre(g_v->sperre);

    static ULONGLONG letztes = GetTickCount64();
    const ULONGLONG jetzt = GetTickCount64();
    const float dt = std::min(.1f, static_cast<float>(jetzt - letztes) / 1000);
    letztes = jetzt;
    g_dt = dt;
    if (const klang::Ton t = std::exchange(g_ton, klang::Keiner); g_aus.klang) klang::spiele(t, g_aus.laut);  // der Ton des letzten Bildes
    const auto e = eingabe::abholen();

    float S = std::min(l.bildB / kMinB, l.bildH / kMinH);
    if (S >= 1) S = std::max(1.f, std::floor(std::min(l.bildB / 1600, l.bildH / 900)));
    const float B = l.bildB / S, H = l.bildH / S;
    m = {e.x / S, e.y / S, e.links, false, false, 0};
    const bool menueDa = g_v->zustand("menue") == Zustand::An;
    static float eimerX = 0, eimerY = 0;
    static bool eimerAlles = false, eimerRechts = false;
    for (auto& q : e.neu) {
        if (q.art == Art::Notaus) {
            g_alleAus = !g_alleAus;
            geheZu(Szene::Spiel);
            g_tEditor = g_tMenue = g_tKarte = 0;
            if (!g_alleAus) melde("Basalt Client", "Back on", &atlas::info_klein);
        } else if (g_alleAus) continue;
        else if (q.art == Art::Menue) {
            if (menueDa && !g_taste && !g_sucheAktiv && !tippt() && g_notiz < 0 && !(rechnerOffen() && (g_aus.taste == VK_RSHIFT || g_aus.taste == VK_LSHIFT))) {  // Umschalt braucht man dort für Klammern
                if (g_szene == Szene::Spiel) geheZu(Seite::Alle); else geheZu(Szene::Spiel); }
        } else if (q.art == Art::SpielRunter || q.art == Art::SpielHoch) spielTaste(q.wert, q.art == Art::SpielRunter);
        else if (q.art == Art::Rad && g_szene == Szene::Spiel) { if (g_zoomt) g_zoomZiel = std::clamp(g_zoomZiel * std::pow(kZoomSchritt, static_cast<float>(q.wert) / 120), kZoomMin, kZoomMax); }
        else if (q.art == Art::SpielKlick) { if (menueDa && g_szene == Szene::Spiel) { overlay::knopfFragen(static_cast<int>(q.x), static_cast<int>(q.y)); eimerX = q.x; eimerY = q.y; eimerRechts = q.wert == 1; eimerAlles = !eimerRechts && (eingabe::unten(VK_LSHIFT) || eingabe::unten(VK_RSHIFT)); } }
        else if (g_szene == Szene::Spiel) continue;
        else if (q.art == Art::Links) { m.klick = true; m.x = q.x / S; m.y = q.y / S; }
        else if (q.art == Art::Rechts) { m.rechts = true; m.x = q.x / S; m.y = q.y / S; }
        else if (q.art == Art::Rad) m.rad += static_cast<float>(q.wert) / 120;
        else if (q.art == Art::Taste) taste(q.wert);
        else if (q.art == Art::Text) buchstabe(q.wert);
    }
    if (g_schliessen && jetzt > g_schliessen) { g_schliessen = 0; geheZu(Szene::Spiel); eingabe::schliessen(); }
    if (g_profilNeu && jetzt > g_profilNeu) profilNachfuehren(false);
    spielWerte(l, dt);
    const int knopf = overlay::knopfGefunden();
    if (g_alleAus) { g_leeren = {}; g_raus = {}; return false; }
    if (std::string warum; !teile::geschuetzt([&] { if (g_raus.an && teile::kaputtSchalter(g_einst, "quickleave") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr); raus(l.bildH, knopf); }, warum)) { rausEnde(nullptr, warum.c_str()); g_v->defekt("quickleave", warum); }
    if (knopf == 2 && (eimerAlles || eimerRechts) && menueDa && g_szene == Szene::Spiel) leerenStart(eimerX, eimerY, l.bildB, l.bildH, eimerRechts);
    if (std::string warum; !teile::geschuetzt([&] { leeren(e.x, e.y); }, warum)) leerenEnde("Stopped", warum.c_str());
    if (knopf == 1 && !eimerRechts && menueDa && g_szene == Szene::Spiel) geheZu(Seite::Alle);
    if (!menueDa && g_szene != Szene::Spiel) geheZu(Szene::Spiel);  // nie in einem Menü festhängen

    naeher(g_tEditor, g_szene == Szene::Editor ? 1.f : 0.f, dt);
    naeher(g_tMenue, g_szene == Szene::Menue ? 1.f : 0.f, dt);
    naeher(g_tKarte, g_szene == Szene::Karte ? 1.f : 0.f, dt);
    const float alles = weich(std::min(1.f, g_tEditor + g_tMenue + g_tKarte));
    if (alles > 0) { l.hinten(alles); l.flaeche({0, 0, l.bildB, l.bildH}, grau(.047f, kDunkel * alles)); }

    l.faktor = S;
    const bool offen = g_szene != Szene::Spiel;
    // In Minecrafts Menüs stören die Anzeigen. Im HUD-Editor sind sie immer zu sehen
    const bool draussen = !eingabe::imSpielmenue(), f3 = draussen && g_f3An && zustand(g_module[kF3]) == Zustand::An;
    frei(l, kChunks, draussen, [&] { chunksMalen(l, B, H); });
    frei(l, kKaesten, draussen, [&] { kaestenMalen(l, B, H); });
    frei(l, kLeben, draussen, [&] { lebenMalen(l, B, H); });
    frei(l, kIchName, draussen, [&] { eigenerName(l, B, H); });
    frei(l, kUmriss, draussen, [&] { umrissMalen(l, B, H); });
    frei(l, kWege, draussen, [&] { wegeMalen(l, B, H); });
    if (g_szene == Szene::Editor || (draussen && !(f3 && g_f3.allein))) hud(l, S, B, H, g_szene == Szene::Editor);
    kreuzHud(l, B, H);
    frei(l, kF3, f3, [&] { f3Malen(l, B); });
    frei(l, kListe, draussen && g_listeAn, [&] { l.deck = weich(gleite(lauf("liste", 6), true, kZeit * .6f)); listeMalen(l, B, H); });
    l.deck = 1;
    if (!g_listeAn) g_lauf[lauf("liste", 6)] = 0;
    frei(l, kFlug, true, [&] { if (const std::string e = spiel::freecamEnde(); !e.empty()) { g_flugAn = false; melde("Freecam", e, &atlas::flug_klein); } });
    frei(l, kTausch, true, tausch);
    if (std::string warum; !teile::geschuetzt([&] {  // auch im Menü und im HUD-Editor, dort soll er beim Ziehen gleich mitwandern
        if (zustand(g_module[kChat]) == Zustand::An && teile::kaputtSchalter(g_einst, "chat") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        chatBild(l, S, B, H);
    }, warum)) { g_v->defekt("chat", warum); melde("Chat", "Error, turned off", &atlas::chat_klein); }
    frei(l, kHaltText, true, itemtext::an);
    frei(l, kShulker, !draussen, [&] { shulkerMalen(l, B, H); });

    // Fehler im Menü: Menü schließen und abschalten, das Spiel läuft weiter
    std::string grund;
    const bool ok = teile::geschuetzt([&] {
        if (offen && teile::kaputtSchalter(g_einst, "menue") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        auto szene = [&](float t, bool dran, auto&& f) {
            if (t <= 0) return;
            const Maus echt = m;
            if (!dran) { m = {}; m.x = m.y = -1e6f; }  // ausblendende Szene reagiert nicht mehr
            l.deck = weich(t);
            l.oy = std::round((1 - weich(t)) * 20 * S);
            f();
            l.deck = 1; l.oy = 0;
            if (!dran) m = echt;
        };
        const Szene jetztDran = g_szene;
        szene(g_tEditor, jetztDran == Szene::Editor, [&] { editor(l, B, H); });
        szene(g_tMenue, jetztDran == Szene::Menue, [&] { if (g_extra >= 0) extraFenster(l, B, H); else fenster(l, B, H); });
        const size_t vorher = l.stuecke.size();
        std::string warum;
        if (!teile::geschuetzt([&] {
            if (jetztDran == Szene::Karte && teile::kaputtSchalter(g_einst, "worldmap") == "betrieb") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
            szene(g_tKarte, jetztDran == Szene::Karte, [&] { weltkarteMalen(l, B, H); });
        }, warum)) {
            l.deck = 1; l.oy = 0; l.schnittWeg(); l.stuecke.resize(vorher); g_tKarte = 0;
            g_v->defekt("worldmap", warum);
            if (g_szene == Szene::Karte) geheZu(Szene::Spiel);
            melde("World Map", "Error, turned off", &atlas::globus_klein);
        }
    }, grund);
    if (!ok) {
        l.deck = 1; l.ox = l.oy = 0; l.schnittWeg(); g_hatFeld = false;
        g_v->defekt("menue", grund);
        geheZu(Szene::Spiel);
        melde("Menu", "Error, turned off", &atlas::info_klein);
    }
    static bool gesagt = false;  // einmal je Start, erst wenn das Hauptmenü da ist
    if (!gesagt && jetzt - g_spielStart > 20000 && g_meldung.rest <= 0 && g_szene == Szene::Spiel && eingabe::vorn()) if (const std::string neu = updateDa(); !neu.empty()) {
        gesagt = true;
        melde("Update " + neu, "See the Basalt menu", &atlas::info_klein);
        g_meldung.rest = g_meldung.dauer = kMeldungUpdate;
    }
    if (g_meldung.bild) {
        naeher(g_meldung.t, g_meldung.rest > 0 ? 1.f : 0.f, dt);
        g_meldung.rest -= dt;
        if (g_meldung.t > 0) meldungZeichnen(l, B, weich(g_meldung.t));
    }
    if (g_szene != Szene::Spiel && eingabe::vorn()) l.bild(atlas::zeiger, m.x, m.y, 2, kWeiss);
    return alles > 0;
}

}  // namespace menue
