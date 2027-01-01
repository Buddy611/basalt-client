// Java-Oberfläche an/aus: trägt unser Pack in Minecrafts Liste der aktiven Packs ein oder aus. Wirkt nach einem Neustart.
#pragma once
#include <string>

namespace packs {

enum class Stand { Fehlt, Aus, An };
Stand stand();
std::string thema();  // Farbthema, dessen Bilder gerade im Pack liegen; leer = noch keins gewählt
bool eigeneWelt(std::wstring* ordner = nullptr);     // läuft gerade eine Welt, die auf diesem PC liegt?
std::wstring optionenDatei();  // options.txt des zuletzt benutzten Minecraft-Kontos, leer = keins gefunden
std::wstring ordner();  // unser Pack, leer = nicht installiert
bool niedrigerSchild(bool an);  // Schild in der Nebenhand tiefer halten, wirkt nach einem Neustart
bool meldungenNeben(int prozent);  // so viel der Breite frei lassen: positiv rechts, negativ links, 0 = Original
bool handelVorschau(bool ja);   // beim Handeln auch die noch gesperrten Stufen zeigen, wirkt nach einem Neustart
bool loeschfeld(bool ja);       // Löschfeld im Kreativ-Inventar
bool ohneEffekte(bool ja);
bool chatMasse(int breite, int schrift);  // in Prozent, 100 = unverändert  // dasselbe für seine Effekt-Symbole
bool ohneKoordinaten(bool ja);  // Minecrafts eigene Koordinaten ausblenden, wirkt nach einem Neustart
bool schalten(bool an, const std::string& thema, std::string& grund);  // andere Packs in der Liste bleiben unverändert

}  // namespace packs
