// Vorschau von Rüstung mit Besätzen: malt eine drehbare Figur in ein Bild. Die Bilder kommen aus dem installierten Spiel.
#pragma once
#include <cstdint>

namespace trims {

struct Material { const char *name, *datei, *palette, *item; };  // palette = gleiches Material am Besatz braucht die dunklere Fassung
struct Muster { const char *name, *datei, *fund; };
struct Farbe { const char *name, *palette, *item; };
constexpr int kMaterialien = 9, kMusterZahl = 19, kFarben = 11;  // Nummer 0 = nichts (außer bei kFarbe)
extern const Material kMaterial[kMaterialien];
extern const Muster kMuster[kMusterZahl];
extern const Farbe kFarbe[kFarben];
struct Stueck { int material = 6, muster = 0, farbe = 0; bool operator==(const Stueck&) const = default; };
constexpr int kB = 300, kH = 420;  // belegter Teil des Bildes, links oben

// false = Bilder werden noch geladen. Wirft, wenn sie fehlen
bool malen(const Stueck (&s)[4], float drehung, float neigung, std::uint32_t* aus, int zeile);

}  // namespace trims
