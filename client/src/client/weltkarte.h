// Erkundete Karte je Welt und Dimension. Bekommt die Stücke der Minimap und merkt sie sich auf der Festplatte.
// Gespeichert wird nur das Bild der Oberfläche, auf einem eigenen Faden.
#pragma once
#include <cstdint>
#include <string>

namespace weltkarte {

constexpr int kB = 1024, kH = 640;  // Größe des Bildes in Punkten

void an(bool ja);
// Jedes Bild beim Lesen gerufen. true = andere Welt, Dimension oder neu beigetreten
bool ort(const std::string& welt, int dimension, int realm);
void stueck(int x, int z, const std::uint32_t* farbe);  // 16 x 16 Punkte, 0 = nichts da
// Ausschnitt um (x, z), ein Punkt = jeder n-te Block. Wirft, wenn das Speichern nicht geht
void bild(int x, int z, int n, std::uint32_t* aus);
unsigned stand();  // ändert sich, wenn es etwas Neues zu sehen gibt
std::string diagnose();

}  // namespace weltkarte
