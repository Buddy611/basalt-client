// Play-Bildschirm (Ore UI, eine Webseite im Spielordner): Das Spiel bekommt beim Öffnen von index.html unsere Kopie mit Anhang.
// Die Kopie entsteht bei jedem Start neu aus dem Original in unserem Ordner. Keine Spieldatei wird geändert.
#pragma once
#include <string>

namespace oreui {

// Kopie schreiben. Muss vor dem Öffnen der Seite fertig sein (ca. 5 s nach dem Start), deshalb als erstes Teil laden.
bool vorbereiten(const std::wstring& ordner, bool ohneWerbung, const std::string& thema, std::string& grund);
void einhaengen();
std::string diagnose();

}  // namespace oreui
