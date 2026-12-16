// Hängt sich an die Bildausgabe des Spiels und lässt dort das Menü zeichnen.
#pragma once
#include <functional>
#include <string>
#include "zeichner.h"

namespace overlay {
// zeichne: füllt die Leinwand, Rückgabe = Spielbild unscharf machen. ausfall: wird einmal gerufen, wenn das Zeichnen scheitert.
void starten(std::function<bool(Leinwand&)> zeichne, std::function<void(const std::string&)> ausfall);  // wirft bei Fehlern
unsigned long long bilder();   // bisher gezeichnet
float fps();
void knopfFragen(int x, int y);  // Liegt dort der Knopf „Basalt Client“ aus dem Pack? Antwort ein paar Bilder später
bool knopfGefunden();            // beides nur aus zeichne heraus
}  // namespace overlay
