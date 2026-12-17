// Merkt sich beim Hinweistext einer Shulkerkiste, was darin ist, und ob dieser Text gerade neben dem Mauszeiger steht.
// Nur lesen. Zwei Einträge in Funktionstabellen werden umgelenkt, beide rufen immer zuerst das Original.
#pragma once
#include <string>
#include "spiel.h"

namespace shulker {

struct Fach { std::string name; int anzahl = 0; };
struct Inhalt { Fach fach[27]; };

struct Funde { spiel::Fund text, hinweis; std::string fehler = "not searched yet"; };
const Funde& suchen(const unsigned char* basis);  // von spiel::suchen gerufen
bool da(std::string& grund);
void einhaengen();
bool gezeigt(Inhalt& aus);   // true = der Hinweis einer gefüllten Shulkerkiste ist gerade zu sehen. Wirft, wenn das Lesen fehlschlägt
std::string diagnose();

}  // namespace shulker
