// Bilder von Items und Blöcken aus den Dateien des installierten Spiels, nur gelesen und nur im Speicher.
// Nichts davon liegt der Mod bei. Gesucht und entpackt wird auf einem eigenen Faden, das Spiel wartet nie darauf.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace itembilder {

constexpr int kKante = 32;
enum class Stand { Wartet, Da, Fehlt };
// name = Kennung wie „minecraft:arrow“. Beim ersten Mal wird das Bild bestellt. aus = kKante x kKante Punkte, RGBA
// Fängt der Name mit „textures/“ an, ist es dieses Bild in echter Größe in der linken oberen Ecke, „#rand“ dahinter = nur seine weißen Punkte
Stand holen(const std::string& name, std::uint32_t* aus);
struct Textur { int b = 0, h = 0; std::vector<std::uint32_t> p; };
Stand textur(const std::string& pfad, Textur& aus);
// Legt die Feuerbilder mit tieferen Flammen ins Pack oder nimmt sie weg. Läuft im Hintergrund, wirkt nach einem Neustart
void niedrigesFeuer(const std::wstring& pack, bool an);
// Nebel unter Wasser und in Lava weit weg, Wasseroberfläche durchsichtiger. Ebenso im Hintergrund und nach einem Neustart
void klareSicht(const std::wstring& pack, bool wasser, bool lava);
// Beine der eigenen Figur schwingen beim Springen mit gehaltener Taste weiter. Ebenso
void beinschwung(const std::wstring& pack, bool an);
std::string diagnose();

}  // namespace itembilder
