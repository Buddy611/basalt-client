// Sammelt Rechtecke, Schrift und Symbole eines Bildes. Gemeinsam für Mod (zeichner.cpp) und Installer.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "design.h"
#include "erzeugt/atlas.h"

struct Rechteck { float x = 0, y = 0, b = 0, h = 0;
    bool drin(float px, float py) const { return px >= x && py >= y && px < x + b && py < y + h; } };

// Sammelt, was in diesem Bild gezeichnet wird. Maße in Menü-Pixeln, faktor rechnet auf den Bildschirm um.
class Leinwand {
public:
    struct Stueck { float ort[4], uv[4], farbe[4], rand[4], schnitt[4], extra[4]; };
    std::vector<Stueck> stuecke;
    float faktor = 1, ox = 0, oy = 0, deck = 1, bildB = 0, bildH = 0;
    Rechteck schnitt;
    const std::uint32_t *kacheln = nullptr;  // Bilder von Items, 8 x 8 Stück (256 x 256), gleiche Regel wie bei der Karte
    unsigned kachelnNr = 0;
    const std::uint32_t* karte = nullptr;  // Bild der Minimap (256 x 256), neu hochgeladen, wenn sich karteNr ändert
    unsigned karteNr = 0;
    const std::uint32_t* gross = nullptr;  // großes Bild (1024 x 640): Weltkarte oder Rüstung, gleiche Regel
    unsigned grossNr = 0;
    Rechteck darunter;  // Bildpunkte, die durchsichtige Flächen vom Spielbild brauchen

    void beginnen(float b, float h) { stuecke.clear(); karte = kacheln = gross = nullptr; darunter = {}; bildB = b; bildH = h; faktor = 1; ox = oy = 0; deck = 1; schnitt = {0, 0, b, h}; }
    void flaeche(Rechteck r, design::Farbe f, design::Farbe rand = {}, float breite = 0, float ecken = 0);
    // Java-Anteil des Stils: schwarzer Rand, oben und links Licht, unten Schatten. tief = eingedrückt (Felder, ausgeschaltet)
    void platte(Rechteck r, design::Farbe f, bool ueber, bool tief = false, float ecken = 0);
    void hinten(float alpha);  // unscharfes Spielbild über alles
    void bild(const atlas::Bild& b, float x, float y, float mal, design::Farbe f);
    // Ausschnitt der Minimap: Mitte und halbe Breite als Anteil des Bildes, Drehung in Bogenmaß
    void kartenbild(Rechteck r, float u, float v, float halb, float drehung, design::Farbe leer, design::Farbe rand, float breite, float ecken);
    void kachel(Rechteck r, int platz, Rechteck teil = {0, 0, 32, 32}, design::Farbe f = design::kWeiss);  // eins der 64 Itembilder, teil = Ausschnitt in Punkten
    void grossbild(Rechteck r, Rechteck teil, design::Farbe leer);  // Ausschnitt des großen Bildes in Punkten
    void farbrad(Rechteck r, float hell, design::Farbe rand, float breite);  // Kreis mit allen Farben, nur in der Mod
    void durchsichtig(Rechteck r, design::Farbe f);  // kehrt das Spielbild dahinter um, nur in der Mod
    void linie(float x0, float y0, float x1, float y1, float dick, design::Farbe f, bool kappe = true);  // kappe = halbe Dicke über die Enden hinaus, damit Ecken schließen
    void pfeil(Rechteck r, float drehung, design::Farbe f, design::Farbe rand);
    void symbol(const atlas::Bild& b, float x, float y, float mal, design::Farbe f);  // mit Schatten
    float breite(const std::string& s, bool titel, float mal) const;
    void text(const std::string& s, float x, float grundlinie, bool titel, float mal, design::Farbe f, bool schatten = true);
    void schnittSetzen(Rechteck r) { schnitt = {r.x * faktor + ox, r.y * faktor + oy, r.b * faktor, r.h * faktor}; }
    void schnittWeg() { schnitt = {0, 0, bildB, bildH}; }

private:
    void dazu(Rechteck r, const float uv[4], design::Farbe f, design::Farbe rand, float ecken, float breite, float art, float weich);
};

// Bausteine, die Menü und Installer gleich zeichnen
void mitte(Leinwand& l, const std::string& s, Rechteck r, bool titel, float mal, design::Farbe f, bool schatten = true);
std::string einzeile(const Leinwand& l, const std::string& s, float breit, float stufe = 2);  // zu lang: hinten abgeschnitten mit „…“
std::vector<std::string> umbruch(const Leinwand& l, const std::string& s, float breit, size_t zeilen);
void absatz(Leinwand& l, const std::string& s, float x, float y, float breit, size_t zeilen, design::Farbe f);
void kreuz(Leinwand& l, Rechteck knopf, design::Farbe f);  // das X zum Schließen, aus Pixeln wie die Schrift
inline float weich(float t) { return 1 - (1 - t) * (1 - t) * (1 - t); }
