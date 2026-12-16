// Alles, was der Installer tut: suchen, von GitHub laden, prüfen, installieren, entfernen. Ohne Fenster, damit es sich testen lässt.
// BC_QUELLE, BC_SPIEL und BC_DATEN sind nur zum Testen da.
#pragma once
#include <string>

namespace arbeit {

constexpr int kFassung = 2;  // Fassung des Installers, steht auch in version.json. Nur erhöhen, wenn alle den neuen Installer brauchen

struct Lage {
    std::wstring spiel;                    // Minecraft-Ordner, leer = nicht gefunden
    bool drauf = false;
    std::string alt, neu, fuer, ist, sha;  // installiert, neueste, gebaut für Minecraft …, vorhandenes Minecraft …
    int installer = kFassung;              // neueste Fassung des Installers
    std::string netzFehler;                // leer = GitHub erreichbar
};

// Melden den Fortschritt von 0 bis 1. Fehler kommen als std::runtime_error mit einem Text für den Nutzer.
using Fortschritt = void (*)(const char* was, float anteil);
Lage nachsehen();
void installieren(const Lage& l, Fortschritt f);
void entfernen(const Lage& l, Fortschritt f);

}  // namespace arbeit
