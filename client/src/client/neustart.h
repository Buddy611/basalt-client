// Minecraft-Einstellungen eines Profils und der automatische Neustart.
// Ein kleines eigenes Programm (BasaltRestart.exe, src/helfer) wartet, bis Minecraft zu ist, trägt dann die Einstellungen ein und startet es auf Wunsch wieder.
// Vorher eintragen bringt nichts: Minecraft schreibt seine options.txt selbst neu.
#pragma once
#include <string>
#include "../gemeinsam/optionen.h"

namespace neustart {

json::Wert optionen();                                      // Tasten, Maus, Grafik, Ton aus der options.txt. Nie Konto-Einträge
bool anders(const json::Wert& werte);                       // weicht etwas davon von der options.txt ab?
// Wird beim nächsten Beenden eingetragen; leeres Objekt = nichts mehr eintragen. von = Profil, dem die jetzigen Minecraft-Einstellungen gehören:
// der Helfer hebt ihren letzten Stand dafür auf (nachtrag), bevor er sie überschreibt
bool vormerken(const json::Wert& werte, const std::string& von, std::string& grund);
bool nachtrag(std::string& von, json::Wert& werte);         // beim Start: was der Helfer aufgehoben hat
bool starten(std::string& grund);                           // nach dem Beenden wieder öffnen. Schließen muss der Aufrufer
bool aufraeumen(std::string& von);                          // beim Start: true = Einstellungen wurden nicht eingetragen (kein Helfer, Fehler)

}  // namespace neustart
