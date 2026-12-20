// Haltbarkeit im Hinweistext beschädigter Items. Hängt sich vor die Textfunktion jeder Item-Art und lässt Minecraft selbst eine Zeile anhängen
#pragma once
#include <string>

namespace itemtext {

const std::string& suchen(const unsigned char* basis);  // Grund, leer = alles gefunden
bool da(std::string& grund);
void einhaengen();
void an();               // jedes Bild, gilt 1 s. Wirft nach mehreren Fehlern
std::string diagnose();

}  // namespace itemtext
