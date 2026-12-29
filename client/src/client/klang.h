#pragma once
// Kurze Töne für das eigene Menü: Minecrafts Klick, zur Laufzeit aus dem installierten Spiel gelesen (nie mitliefern).
// Geht das nicht, selbst gerechnete Töne
namespace klang {
enum Ton { Keiner, Klick, Auf, Zu, An, Aus, Fehler, Zahl };  // je größer, desto wichtiger: je Bild wird nur einer gespielt
void spiele(Ton t, int lautstaerke);                          // 0 bis 100, kehrt sofort zurück
}
