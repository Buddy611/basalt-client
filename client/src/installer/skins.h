// Skins im Launcher: eigene Bilder verwalten, tragen und die Figur malen.
// Welcher Skin gewählt ist, merkt sich Minecraft in options.txt und im Charakterprofil. Beides bleibt unberührt: hat man einmal einen Skin
// in Minecraft geladen, tauscht der Launcher nur dessen Bilddatei in custom_skins aus.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace skins {

struct Bild { int b = 0, h = 0; std::vector<std::uint32_t> p; };  // 0xAARRGGBB
struct Skin { std::string name; bool schmal = false; Bild bild; std::wstring ordner; };  // schmal = dünne Arme. Name leer = der aus Minecraft

struct Stand {
    Skin minecraft;            // was ohne uns zu sehen wäre, aus dem installierten Spiel gelesen, nie mitgeliefert
    bool bereit = false;       // in Minecraft ist ein selbst geladener Skin gewählt, nur dann geht das Tragen
    bool eigen = false;        // in Minecraft selbst gebaute Figur: die kann der Launcher nicht malen
    std::vector<Skin> alle;
    std::vector<std::wstring> ordner;  // Unterordner, auch leere. Eine Ebene, Namen von Skins gibt es über alle hinweg nur einmal
    std::string an;            // Name des getragenen Skins, leer = der aus Minecraft
};
Stand lesen(const std::wstring& spiel);
// Fehler kommen als std::runtime_error mit einem Text für den Nutzer
std::string hinzu(const std::wstring& datei, const std::wstring& ordner);  // ein Ordner kommt mit allen Skins darin
std::wstring ort(const std::wstring& ordner);               // legt ihn an, wenn er fehlt
//             // prüft und kopiert ein PNG, liefert den Namen
void entfernen(const std::string& name);                    // in den Papierkorb
void tragen(const std::string& name);                       // leer = wieder der aus Minecraft. Gilt ab dem nächsten Start
void aufraeumen();                                          // beim Deinstallieren: Pack weg, vorige Auswahl zurück

// Figur von schräg vorn, aus = b x h Punkte, 0 = durchsichtig. mal = Punkte je Skin-Punkt, die Figur ist 32 hoch
void malen(const Skin& s, float drehung, float neigung, float kopfDrehung, float kopfNeigung, float mal, std::uint32_t* aus, int b, int h);
Bild kopf(const Skin& s);                                   // Gesicht, 8 x 8

}  // namespace skins
