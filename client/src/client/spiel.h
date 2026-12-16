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
struct Funde { Fund sichtfeld, helligkeit, kreuz; Wege wege; };
Funde suchen(const unsigned char* basis);  // basis = Anfang einer geladenen Programmdatei

void vorbereiten();                         // einmal beim Start, dauert einen Moment
bool sichtfeldDa(std::string& grund);
bool helligkeitDa(std::string& grund);
bool kreuzDa(std::string& grund);
bool ortDa(std::string& grund);
bool biomDa();
void sichtfeldEinhaengen();
void helligkeitEinhaengen();
void kreuzEinhaengen();
void ortEinhaengen();

void zoom(float faktor);                    // jedes Bild; 1 = normal. Bleibt der Aufruf aus, gilt nach 1 s wieder 1
void helligkeit(float wert);                // 0 = Einstellung des Spiels
void kreuzWeg(bool weg);                    // jedes Bild; true = Minecraft zeichnet sein Fadenkreuz nicht. Bleibt der Aufruf aus, ist es nach 0,5 s wieder da
bool kreuzGefragt();                        // false = Minecraft zeigt gerade keines (Anzeigen versteckt, Hauptmenü)
struct Ort { float x = 0, y = 0, z = 0, drehung = 0; std::string biom; };  // Füße des Spielers, Drehung wie in Java (0 = Süden)
bool ort(Ort& aus);                         // false = gerade in keiner Welt. Wirft, wenn das Lesen fehlschlägt
std::string diagnose();                     // fürs Log: wie oft das Spiel gefragt hat

}  // namespace spiel
