// Alles, was Installer und Launcher tun (dieselbe Datei, der Launcher liegt in seinem eigenen Ordner): suchen, von GitHub laden, prüfen, installieren, entfernen. Ohne Fenster, damit es sich testen lässt.
// BC_QUELLE, BC_SPIEL, BC_DATEN und BC_LAUNCHER sind nur zum Testen da.
#pragma once
#include "../gemeinsam/json.h"
#include <string>
#include <vector>
#include "fassung.h"

namespace arbeit {

constexpr int kFassung = BC_FASSUNG;

struct Neues { std::string version, datum; std::vector<std::string> punkte; };  // ein Punkt mit # davor ist eine Überschrift

struct Lage {
    std::wstring spiel;                    // Minecraft-Ordner, leer = nicht gefunden
    bool drauf = false, an = true;         // an = Minecraft lädt die Mod, siehe schalten()
    std::string alt, neu, fuer, ist, sha;  // installiert, neueste, gebaut für Minecraft …, vorhandenes Minecraft …
    int installer = kFassung;              // neueste Fassung des Installers
    std::string launcherSha;
    std::vector<Neues> neues;              // Changelog, neueste zuerst
    bool launcher = false, ohneLauncher = false;  // Launcher ist da, oder wurde ausdrücklich abgewählt
    std::string netzFehler;                // leer = GitHub erreichbar
};

// Melden den Fortschritt von 0 bis 1. Fehler kommen als std::runtime_error mit einem Text für den Nutzer.
using Fortschritt = void (*)(const char* was, float anteil);
Lage nachsehen();
void installieren(const Lage& l, Fortschritt f);
void entfernen(const Lage& l, bool daten, Fortschritt f);  // Mod und Launcher, auf Wunsch auch Einstellungen, Profile, Karten, Skins
std::wstring launcherOrt();                    // leer = im Test ohne Launcher
bool imLauncher();                             // läuft diese Datei als Launcher?
void launcherAnlegen();                        // kopiert diese Datei in seinen Ordner und legt Verknüpfungen an
void ohneLauncher(const Lage& l, bool ja);     // Wahl im Installer merken
bool launcherErneuern(const Lage& l);          // lädt eine neuere Fassung, sie gilt ab dem nächsten Öffnen
// Aus: der Lader wird umbenannt und das Pack aus Minecrafts Liste genommen, von uns startet dann nichts mehr. Einstellungen bleiben
void schalten(const Lage& l, bool an);

std::wstring datenOrdner();                    // Einstellungen der Mod und Skins
std::wstring optionen();                       // options.txt des zuletzt benutzten Kontos, leer = Minecraft noch nie gestartet
std::wstring skinPack();                       // Ordner unseres Skin-Packs
void mussZuSein();                             // wirft, solange Minecraft läuft
std::string spielerName();                     // Name im Spiel, vor der ersten Welt der Xbox-Name. Nur zum Anzeigen auf diesem PC. Leer = nicht angemeldet
struct Aussehen { std::string thema = "basalt"; unsigned farbe = 0xA6A3A0; bool bewegung = true; };
Aussehen aussehen();                           // Farbthema und Animationen der Mod
void thema(const std::string& id, unsigned farbe);
struct ProfilInhalt { json::Wert client; bool ui = false, minecraft = false; };  // client = Einstellungen der Mod, minecraft = Minecrafts Einstellungen gehören dazu
struct Profile { std::string an; std::vector<std::string> namen; std::vector<ProfilInhalt> inhalt; };  // an = aktives Profil, leer = keins. inhalt[0] = wie es gerade eingestellt ist, dann je Profil einer
Profile profile();                             // im Mod-Menü angelegt
void profilWaehlen(const std::string& name);   // leer = keins, dann bleibt alles eingestellt. Gilt ab dem nächsten Start

}  // namespace arbeit
