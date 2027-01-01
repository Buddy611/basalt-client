// Sucht alle Signaturen in einer Minecraft.Windows.exe, ohne das Spiel zu starten (die Datei wird nur gelesen).
// Aufruf: spielpruefung [Pfad]   Ergebnis 0 = alles gefunden
#include <windows.h>
#include <cstdio>
#include "../src/client/itemtext.h"
#include "../src/client/shulker.h"
#include "../src/client/spiel.h"
#include "../src/client/welt.h"
#include "../src/client/weltrahmen.h"
#include "../src/client/weltkarte.h"

// Die Karte wird hier nicht gebraucht
namespace weltkarte { bool ort(const std::string&, int, int) { return false; } void stueck(int, int, const std::uint32_t*) {} }

int main(int n, char** a) {
    const char* pfad = n > 1 ? a[1] : "C:\\XboxGames\\Minecraft for Windows\\Content\\Minecraft.Windows.exe";
    HANDLE f = CreateFileA(pfad, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    HANDLE k = f != INVALID_HANDLE_VALUE ? CreateFileMappingW(f, nullptr, PAGE_READONLY | SEC_IMAGE, 0, 0, nullptr) : nullptr;
    auto* basis = k ? static_cast<const unsigned char*>(MapViewOfFile(k, FILE_MAP_READ, 0, 0, 0)) : nullptr;
    if (!basis) { std::printf("%s laesst sich nicht lesen (%lu)\n", pfad, GetLastError()); return 2; }
    const ULONGLONG t = GetTickCount64();
    const auto r = spiel::suchen(basis);
    const auto& sh = shulker::suchen(basis);
    int fehler = 0;
    const struct { const char* n; const spiel::Fund& f; } alle[]{{"Sichtfeld (Zoom)", r.sichtfeld}, {"Helligkeit (Fullbright)", r.helligkeit}, {"Fadenkreuz (Crosshair)", r.kreuz}, {"Ansicht (Freelook)", r.ansicht}, {"Figur drehen (Freelook)", r.figur}, {"Kamera (Freecam)", r.kameraOrt}, {"Realm erkennen (Freecam)", r.realm}, {"Trade freigeschaltet (Locked Trades)", r.handel}, {"HUD-Angaben (Chat)", r.hud}, {"Eigener Rahmen (Block Outline)", r.rahmen}, {"Kistentext (Shulker Preview)", sh.text}, {"Hinweis (Shulker Preview)", sh.hinweis}};
    for (auto& e : alle) {
        std::printf("%s %s: %s", e.f.fehler.empty() ? "ok    " : "FEHLT ", e.n, e.f.fehler.empty() ? "Tabellenplaetze" : e.f.fehler.c_str());
        for (auto* p : e.f.plaetze) std::printf(" +0x%llX", static_cast<unsigned long long>(reinterpret_cast<const unsigned char*>(p) - basis));
        std::puts("");
        fehler += !e.f.fehler.empty();
    }
    const auto& w = r.wege;
    std::string grund;
    const bool rahmen = weltrahmen::da(grund);
    fehler += !rahmen;
    std::printf("%s In der Welt zeichnen (Block Outline): %s\n", rahmen ? "ok    " : "FEHLT ", rahmen ? weltrahmen::gefunden().c_str() : grund.c_str());
    std::printf("%s Ort (Coordinates): %s", w.fehler.empty() ? "ok    " : "FEHLT ", w.fehler.c_str());
    if (w.fehler.empty()) std::printf("Spiel +0x%X, Spieler Platz 0x%X, Koerper +0x%X, Drehung +0x%X", w.klient, w.spieler, w.koerper, w.drehung);
    std::printf("\n%s Biom: %s", w.biom ? "ok    " : "FEHLT ", w.biomFehler.c_str());
    if (w.biom) std::printf("Dimension +0x%X, Welt Platz 0x%X, Name +0x%X, Funktion +0x%llX", w.dimension, w.welt, w.biomName, static_cast<unsigned long long>(static_cast<const unsigned char*>(w.biom) - basis));
    std::puts("");
    fehler += !w.fehler.empty() + !w.biom;
    const char* namen[]{"Items (Armor, Item Counter)", "Effekte (Effects)", "Blick und Weltname (Waypoints)", "Karte (Minimap)", "Angesehener Block (Block Outline)", "Spielerliste (Player List)", "Wesen (Hitboxes)", "Hunger (Food)", "Leben (Health Indicator)", "Rollen und eigener Name (Player List, Own Name)", "Namen der Wesen (Info Box)"};
    for (int i = 0; i < welt::kGruppen; ++i) {
        const auto& g = welt::fehler(static_cast<welt::Gruppe>(i));
        std::printf("%s %s: %s\n", g.empty() ? "ok    " : "FEHLT ", namen[i], g.empty() ? welt::stellen(static_cast<welt::Gruppe>(i)).c_str() : g.c_str());
        fehler += !g.empty();
    }
    std::printf("%s Shulkerkiste lesen: %s\n", sh.fehler.empty() ? "ok    " : "FEHLT ", sh.fehler.c_str());
    fehler += !sh.fehler.empty();
    const auto& it = itemtext::suchen(basis);
    std::printf("%s Text der Items (Item Durability): %s\n", it.empty() ? "ok    " : "FEHLT ", it.empty() ? itemtext::diagnose().c_str() : it.c_str());
    fehler += !it.empty();
    std::printf("Suche dauerte %llu ms\n", GetTickCount64() - t);
    return fehler ? 1 : 0;
}
