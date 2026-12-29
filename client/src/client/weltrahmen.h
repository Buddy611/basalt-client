// Block Outline und Hitboxes. Block Outline: Minecraft zeichnet den Rahmen selbst in die Welt, aber mit der echten Form und unserer Farbe.
// So verdecken ihn Zäune, Gitter und Pflanzen auf den Bildpunkt genau. Sein eigener Rahmen (immer ein ganzer Kasten) fällt solange weg.
#pragma once
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace spiel { struct Fund; }
namespace weltrahmen {

struct Farbe { float r = 1, g = 1, b = 1, a = 1; };
struct Werte { bool an = false, regenbogen = false; float dick = 3, hoehe = 1080; int tempo = 5; Farbe farbe; };  // dick in Bildpunkten, hoehe = Höhe des Bildes

void suchen(const unsigned char* basis, const spiel::Fund& optionen);  // optionen = Tabellenplätze der Abfrage „Outline Selection“
bool da(std::string& grund);
void einhaengen();
void setze(const Werte& w);                       // jedes Bild. Bleibt der Aufruf aus, zeichnet nach 0,5 s wieder Minecraft. Wirft, wenn es fehlschlug
std::string gefunden();                           // Fundstellen für spielpruefung.exe
// Weitere Linien in der Welt (Hitboxes). Die Quelle wird beim Zeichnen gefragt, so passt der Ort zum selben Bild. nah = vor allem anderen statt hinter Blöcken
struct Linie { float p[3], q[3]; Farbe farbe; float dick; bool nah; };
using Quelle = std::function<void(std::vector<Linie>&)>;
void setzeLinien(Quelle q, float hoehe);          // jedes Bild, sonst wie setze. Leere Quelle = nichts
unsigned gezeichnet();                            // fürs Log
using Kante = std::array<float, 6>;               // Anfang und Ende in der Welt
std::vector<Kante> kanten(const std::vector<std::array<float, 6>>& teile);  // nur wo die Form einen Knick hat, zwischen zwei Teilen keine

}  // namespace weltrahmen
