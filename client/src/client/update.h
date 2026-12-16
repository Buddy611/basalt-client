// Schaut nach dem Start einmal auf GitHub nach der neuesten Version. Lädt und installiert nichts, das macht der Installer.
#pragma once
#include <functional>
#include <string>

namespace update {
bool neuer(const std::string& a, const std::string& b);     // Ist Version a neuer als b? Unlesbares zählt nie als neuer
void pruefen(std::function<void(const std::string&)> defekt);  // im Hintergrund, höchstens einmal je Spielstart erfolgreich
std::string gefunden();                                      // neuere Version, sonst leer
void seiteOeffnen();                                         // Download-Seite im Browser, im Hintergrund
}  // namespace update
