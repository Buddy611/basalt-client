// HUD-Editor, Mod-Menü, Modul-Einstellungen und die HUD-Module.
#pragma once
#include <string>
#include "teile.h"
#include "zeichner.h"

namespace menue {
void einrichten(teile::Verwaltung* v, json::Wert& einstellungen, const std::string& spielVersion);  // vor dem Overlay
void bereit();                        // alle Teile gestartet, ab jetzt lässt sich das Menü öffnen
bool zeichne(Leinwand& l);            // jedes Bild; true = Spielbild unscharf
bool zuSpeichern(json::Wert& aus);    // neue Einstellungen seit dem letzten Aufruf?
}  // namespace menue
