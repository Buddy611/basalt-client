// Alle Design-Werte der Client-Menüs. Beschreibung und Herkunft: client/design.md
#pragma once
namespace design {

struct Farbe { float r, g, b, a; };
constexpr Farbe grau(float v, float a) { return {v, v, v, a}; }
constexpr Farbe hex(unsigned v, float a = 1) { return {(v >> 16 & 255) / 255.f, (v >> 8 & 255) / 255.f, (v & 255) / 255.f, a}; }

constexpr unsigned kMarke = 0x6B6F75;  // Fläche des Pack-Knopfs „Basalt Client“, gleich BTN_CLIENT in pack/tools/texturen_bauen.py
constexpr unsigned kMarkeRaus = 0xAA3C38;   // unsichtbarer Knopf für „Quick Leave“, wenn man darauf zeigt, gleich MARKE_RAUS in pack/tools/themen.py
constexpr unsigned kMarkeEimer = 0xB04A44;  // Fläche des Löschfelds, wenn man darauf zeigt, gleich MARKE_EIMER in pack/tools/themen.py
constexpr unsigned kMarkeDunkel = 0x484C52;  // derselbe Knopf im Escape-Menü, gleich BTN_CLIENT_DUNKEL
// Dieselben Knöpfe im Farbthema, mit dem Minecraft gestartet ist, und im zuletzt gewählten (Minecraft kann Bilder schon beim Betreten einer Welt neu laden)
inline unsigned g_marken[4]{kMarke, kMarkeDunkel, kMarke, kMarkeDunkel};
constexpr unsigned kAkzent = 0xA6A3A0;
// Deckkraft der Akzentfarbe
constexpr float kFenster = .12f, kLinie = .31f, kKarteAn = .34f, kKnopf = .62f, kKnopfHover = .85f, kFeld = .95f, kStartKnopf = .20f;
constexpr Farbe kKarteAus = grau(.08f, .28f);
constexpr float kInhaltAus = .56f, kLeisteRuhig = .62f;
constexpr Farbe kText = grau(.95f, 1), kWeiss = grau(1, 1), kNeben = grau(.82f, 1), kSchatten = grau(0, .38f);
constexpr Farbe kNeu = hex(0xFFD84A), kGut = hex(0x3FC046), kAus = hex(0x8A8A8A), kDefekt = hex(0xEF4444), kWeg = hex(0xF01818);
// Java-Anteil (gemischter Stil): schwarzer Rand, Lichtkante, Schattenkante; eingedrückte Felder umgekehrt
constexpr Farbe kPlatteRand = grau(0, .82f), kLicht = grau(1, .30f), kKante = grau(0, .30f), kTiefDunkel = grau(0, .34f), kTiefHell = grau(1, .10f), kGrube = grau(0, .34f);
constexpr float kDunkel = .35f;  // Abdunklung des Spiels hinter dem Menü

constexpr float kLeisteB = 102, kAbstand = 12, kFensterB = 900, kFensterH = 660, kKopfH = 94, kFussH = 52;
constexpr float kKarteB = 417, kKarteH = 108, kInnen = 22, kRahmen = 2;
constexpr float kMinB = 1120, kMinH = 720;  // darunter wird das Menü verkleinert
// Fenster des Installers: Kopf niedriger als im Menü, sonst dieselben Maße
constexpr int kInstB = 720, kInstH = 492, kLaunchB = 980, kLaunchH = 652;
constexpr float kInstKopfH = 70, kInstFeldH = 62, kInstKnopfH = 64;
constexpr Farbe kKeuleRand = hex(0x1A0F08), kKeuleFleisch = hex(0xB8733F), kKeuleHell = hex(0xE09A5C), kKeuleKnochen = hex(0xF2E8D5), kKeuleLeer = hex(0x3A2A22), kSatt = hex(0xFFD21F);  // Anzeige „Food“
constexpr float kKeuleMal = 4;                       // ein Punkt der Keule
constexpr unsigned kChunkEcke = 0x4F8EFF, kChunkNachbar = 0xEF4444;
constexpr float kFach = 48;                          // Feld wie im Inventar (Anzeige „Armor“)
constexpr Farbe kFachRahmen = hex(0x8B8B8B), kFachInnen = hex(0x2B2B2B, .78f), kVoll = hex(0x55FF55), kHalb = hex(0xFFFF55), kWenig = hex(0xFFAA00), kLeer = hex(0xFF5555);
constexpr float kKartenKante = 176;                  // Minimap bei Größe 100
constexpr Farbe kKarteLeer = hex(0x1E1E1F, .72f);    // noch nicht geladene Stellen
constexpr float kKisteFach = 72, kKisteBild = 64, kKisteRand = 10;  // Shulker-Vorschau: so groß wie Minecrafts Felder bei Oberflächengröße 4
constexpr Farbe kZeileGrau = grau(.31f, .56f);       // F3: Streifen hinter jeder Zeile
constexpr Farbe kListeHinten = grau(0, .50f), kListeZeile = grau(1, .13f);  // Spielerliste
constexpr float kZeit = .2f, kMeldung = 2.f, kMeldungUpdate = 8.f, kRaster = 8;

// Zoom: Wirkung pro Raste am Mausrad, Grenzen, Tempo der Bewegung. Fullbright: zusätzliche Helligkeit bei 100 %
constexpr float kZoomSchritt = 1.2f, kZoomMin = 1.2f, kZoomMax = 50, kZoomTempo = 14, kHellMax = 24;

}  // namespace design
