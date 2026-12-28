// Maus und Tastatur fürs Menü. Ist es offen, bekommt das Spiel nichts davon mit.
#pragma once
#include <windows.h>
#include <string>
#include <vector>

namespace eingabe {

enum class Art { Links, LinksHoch, Rechts, Rad, Taste, Text, Menue, Notaus, SpielRunter, SpielHoch, SpielKlick };  // Spiel… = Taste beim Spielen, für Hotkeys. SpielKlick = Klick in einem Menü des Spiels
struct Ereignis { Art art; float x = 0, y = 0; int wert = 0; };
struct Stand { float x = 0, y = 0; bool links = false; std::vector<Ereignis> neu; };

void verbinden(HWND fenster);      // hängt sich an das Spielfenster
bool gameInputSperren(std::string& meldung);  // true = erledigt (gesperrt oder nicht nötig), sonst später nochmal
std::string diagnose();            // was am Spiel gefunden wurde, fürs Log
std::string ziehDiagnose();        // Mouse Tweaks, fürs Log
Stand abholen();                   // seit dem letzten Bild
void offen(bool an);               // Menü auf/zu
void menueTaste(int vk);
void lebenszeichen();              // jedes gezeichnete Bild; bleibt es aus, wird die Eingabe freigegeben
bool imSpielmenue();               // Zeiger frei: Hauptmenü, Einstellungen, Marketplace, Profil, Inventar, Chat … Unbekannt = false
bool steuert();                    // Spieler läuft herum: kein Chat, kein Inventar, kein Menü
void radFuerUns(bool an, float mausTempo);  // beim Zoomen: Mausrad bleibt bei uns, Kamera dreht langsamer
void schliessen();                 // Minecraft schließen wie mit dem X am Fenster
bool vorn();                       // Spielfenster im Vordergrund?
constexpr int kHalten = 4;         // 0 Rennen, 1 Schleichen
void halten(int nr, int taste);    // jedes Bild: diese Taste (VK, ohne links/rechts) schaltet um statt gehalten zu werden. 0 = aus, lässt los
bool gehalten(int nr);             // gerade für den Spieler gedrückt?
void schweben(bool an);            // Freecam: Tasten und Klicks bekommt das Spiel nicht, nur Umsehen, Esc und F11 gehen weiter
void kombiTaste(int vk);            // F3 halten und G oder B dazu: diese beiden bekommt Minecraft dann nicht
void zeigerAuf(int x, int y);      // Zeiger im Spielfenster versetzen, linke Taste drücken und loslassen. Wie mit der Maus, nur für „Trash Slot“
void druecken(bool runter);
void escape();                     // Esc antippen, nur für „Quick Leave“
void ziehKlicks(float schritt);     // Mouse Tweaks: Umschalt + Links ziehen klickt nach je so vielen Bildpunkten neu, 0 = aus. Nur in Menüs des Spiels
bool unten(int vk);                // echte Taste gerade gedrückt?
int klicks(int taste);             // Klicks in der letzten Sekunde: 0 links, 1 rechts

}  // namespace eingabe
