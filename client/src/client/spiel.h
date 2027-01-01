// Eingriffe in Minecraft selbst: Sichtfeld der Kamera (Zoom) und Helligkeit (Fullbright).
// Fadenkreuz: Minecrafts eigenes weglassen, solange unseres zu sehen ist.
// Dazu Lesen von Ort, Blickrichtung und Biom des Spielers (nur lesen, auf dem Faden des Spiels).
// Geändert werden nur Einträge in Funktionstabellen, nie der Programmcode und nie eine gespeicherte Einstellung.
#pragma once
#include <string>
#include <vector>

namespace spiel {

struct Fund { std::vector<void**> plaetze; std::string fehler = "not searched yet"; };  // Tabellenplätze, die auf die Funktion zeigen
// Abstände und Plätze, um vom Spiel zum Spieler und zum Biom zu kommen. biom = nullptr: Biom nicht gefunden
struct Wege { int klient, spieler, drehung, koerper, dimension, welt, biomName; void* biom; std::string fehler, biomFehler; };
struct Funde { Fund sichtfeld, helligkeit, kreuz, ansicht, figur, kameraOrt, realm, handel, hud; Wege wege; Fund rahmen; const void* rahmenStelle = nullptr; };
// Funktion mit diesem Muster und alle Tabellenplätze, die auf sie zeigen. pruefe bekommt die Fundstelle
Fund finde(const unsigned char* basis, const char* sig, size_t hoechstens, bool (*pruefe)(const unsigned char*));
void einhaengen(const Fund& f, void* neu, void** alt);  // bleibt eingehängt, ausgeschaltet reicht sie nur durch
Funde suchen(const unsigned char* basis);  // basis = Anfang einer geladenen Programmdatei

void vorbereiten();                         // einmal beim Start, dauert einen Moment
bool sichtfeldDa(std::string& grund);
bool helligkeitDa(std::string& grund);
bool kreuzDa(std::string& grund);
bool freelookDa(std::string& grund);
bool ortDa(std::string& grund);
bool biomDa();
void sichtfeldEinhaengen();
void ansichtEinhaengen();
void helligkeitEinhaengen();
void kreuzEinhaengen();
bool rahmenDa(std::string& grund);
void rahmenEinhaengen();                   // für Block Outline, siehe weltrahmen.h
void freelookEinhaengen();
bool freecamDa(std::string& grund);
void freecamEinhaengen();
void ortEinhaengen();
bool chatDa(std::string& grund);
void chatEinhaengen();
void chatWeg(bool weg);  // jedes Bild; true = Minecraft zeigt den Chat beim Spielen nicht. Bleibt der Aufruf aus, ist er nach 1 s wieder da. Wirft, wenn es fehlschlug
void chatOrt(float x, float y);  // jedes Bild; so weit ist der Chat verschoben, in Punkten von Minecrafts Oberfläche. Nach 1 s ohne Aufruf gilt das Original
bool handelDa(std::string& grund);
void handelEinhaengen();

void zoom(float faktor);                    // jedes Bild; 1 = normal. Bleibt der Aufruf aus, gilt nach 1 s wieder 1
void helligkeit(float wert);                // 0 = Einstellung des Spiels
void kreuzWeg(bool weg);                    // jedes Bild; true = Minecraft zeichnet sein Fadenkreuz nicht. Bleibt der Aufruf aus, ist es nach 0,5 s wieder da
void rahmenAn();                            // jedes Bild, in dem in der Welt gezeichnet wird: Minecraft kommt dann auch an der Stelle vorbei, wenn „Outline Selection“ aus ist
bool rahmenGewollt();                       // was dort wirklich eingestellt ist
void freelook(bool an);                     // jedes Bild; true = Blick von außen, die Maus dreht nur die Kamera. Bleibt der Aufruf aus, ist sofort alles wieder normal
int ansicht();                              // 0 = eigene Augen, 1 = von hinten, 2 = von vorn, was Minecraft eingestellt hat. Unbekannt = 0
void handelFrei(bool frei);                 // jedes Bild; true = auch gesperrte Trades lassen sich anklicken. Bleibt der Aufruf aus, gilt nach 1 s wieder das Original. Wirft, wenn es fehlschlug
bool freelookLaeuft();                      // Kamera zeigt noch woanders hin als die Figur
// Freecam: verschiebt nur, wo die Kamera steht. Die Figur bleibt, wo sie ist, der Server erfährt nichts davon
struct Flug { bool an = false, waende = true, selbst = true; float rechts = 0, hoch = 0, vor = 0, tempo = 10, weite = 48; };  // tempo in Blöcken je Sekunde. selbst = die eigene Figur ist zu sehen, dafür steht die Kamera etwas hinter ihr
void freecam(const Flug& f);                // jedes Bild. Bleibt der Aufruf aus, ist die Kamera sofort zurück
std::string freecamEnde();                  // einmal nach jedem Ende, das nicht vom Spieler kam, sonst leer. Wirft, wenn ein Zugriff fehlschlug
bool kreuzAusgelassen();                    // fehlt Minecrafts Fadenkreuz in diesem Bild?
bool guiMass(float& b, float& h);           // Breite und Höhe von Minecrafts Oberfläche, false = nicht gefunden
bool kreuzGefragt();                        // false = Minecraft zeigt gerade keines (Anzeigen versteckt, Hauptmenü)
struct Ort { float x = 0, y = 0, z = 0, drehung = 0; std::string biom; };  // Füße des Spielers, Drehung wie in Java (0 = Süden)
bool ort(Ort& aus);                         // false = gerade in keiner Welt. Wirft, wenn das Lesen fehlschlägt
std::string diagnose();                     // fürs Log: wie oft das Spiel gefragt hat

}  // namespace spiel
