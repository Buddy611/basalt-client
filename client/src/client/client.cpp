// client.dll: startet alle Teile der Reihe nach und speichert Einstellungen.
#include "../gemeinsam/schnittstelle.h"
#include "eingabe.h"
#include "itembilder.h"
#include "menue.h"
#include "oreui.h"
#include "overlay.h"
#include "itemtext.h"
#include "shulker.h"
#include "spiel.h"
#include "teile.h"
#include "update.h"
#include "welt.h"

namespace {

constexpr int kStabilNachSekunden = 30;
schutz::Absturzschutz* g_schutz;
teile::Verwaltung* g_teile;
wchar_t g_ende[1024];
LPTOP_LEVEL_EXCEPTION_FILTER g_vorher;

LONG WINAPI beiAbsturz(EXCEPTION_POINTERS* e) {
    static LONG einmal = 0;
    if (InterlockedExchange(&einmal, 1) == 0) g_schutz->abgestuerzt();
    return g_vorher ? g_vorher(e) : EXCEPTION_CONTINUE_SEARCH;
}

std::string spielVersion() {
    const std::wstring p = dateien::modulPfad(nullptr);
    using Groesse = DWORD(WINAPI*)(LPCWSTR, LPDWORD);
    using Lesen = BOOL(WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID);
    using Frage = BOOL(WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
    HMODULE v = LoadLibraryExW(L"version.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!v) return "unbekannt";
    auto g = reinterpret_cast<Groesse>(GetProcAddress(v, "GetFileVersionInfoSizeW"));
    auto l = reinterpret_cast<Lesen>(GetProcAddress(v, "GetFileVersionInfoW"));
    auto q = reinterpret_cast<Frage>(GetProcAddress(v, "VerQueryValueW"));
    const DWORD n = g && l && q ? g(p.c_str(), nullptr) : 0;
    if (!n) return "unbekannt";
    std::string b(n, '\0');
    VS_FIXEDFILEINFO* f = nullptr; UINT m = 0;
    if (!l(p.c_str(), 0, n, b.data()) || !q(b.data(), L"\\", reinterpret_cast<void**>(&f), &m) || !f) return "unbekannt";
    return std::to_string(HIWORD(f->dwFileVersionMS)) + "." + std::to_string(LOWORD(f->dwFileVersionMS)) + "." +
           std::to_string(HIWORD(f->dwFileVersionLS)) + "." + std::to_string(LOWORD(f->dwFileVersionLS));
}

}  // namespace

extern "C" __declspec(dllexport) int __cdecl ClientStart(const StartInfo* i) {
    if (!i || i->groesse != sizeof(StartInfo)) return 1;
    const std::wstring ordner = i->ordner;
    g_schutz = new schutz::Absturzschutz(ordner);
    wcscpy_s(g_ende, g_schutz->endeDatei().c_str());
    g_vorher = SetUnhandledExceptionFilter(beiAbsturz);

    g_teile = new teile::Verwaltung(ordner, *g_schutz);
    dateien::log(ordner, "Basalt Client startet, Version " BASALT_VERSION ", Minecraft " + spielVersion());
    json::Wert einst = teile::einstellungenLaden(ordner);
    menue::einrichten(g_teile, einst, spielVersion());  // ergänzt, was neue Module brauchen

    auto teil = [](const char* name, const char* anzeige, bool kern, std::function<bool(std::string&)> pruefen, std::function<void()> starten) {
        teile::Teil t;
        t.name = name; t.anzeige = anzeige; t.kern = kern; t.pruefen = std::move(pruefen); t.starten = std::move(starten);
        g_teile->hinzu(std::move(t));
    };
    const auto overlayLaeuft = [](std::string& grund) {
        if (g_teile->zustand("overlay") == teile::Zustand::An) return true;
        grund = "Overlay is not running";
        return false;
    };
    const auto nichts = [] {};
    // Als Erstes: Minecraft öffnet die Seite wenige Sekunden nach dem Start, Suche und Anzeige dauern länger
    bool ohneWerbung = true;
    std::string thema;
    if (const json::Wert* a = einst.finde("aussehen")) thema = a->text("thema");
    if (const json::Wert* t = einst.finde("teile")) if (const json::Wert* p = t->finde("playscreen")) ohneWerbung = p->wahr("ohneWerbung", true);
    teil("playscreen", "Play Screen", false, [=](std::string& g) { return oreui::vorbereiten(ordner, ohneWerbung, thema, g); }, oreui::einhaengen);
    const auto suchen = [ordner](std::string&) {
        if (std::string g; !teile::geschuetzt(spiel::vorbereiten, g)) dateien::log(ordner, "Suche im Spiel abgebrochen: " + g);
        return true;
    };
    teil("overlay", "Overlay", true, suchen, [ordner] {
        overlay::starten(menue::zeichne, [ordner](const std::string& grund) {
            dateien::log(ordner, "Anzeige ausgefallen: " + grund);
            for (auto* n : {"overlay", "menue"}) g_teile->defekt(n, grund);
        });
        dateien::log(ordner, eingabe::diagnose());
    });
    teil("menue", "Menu", true, overlayLaeuft, nichts);
    teil("fps", "FPS", false, overlayLaeuft, nichts);
    teil("cps", "CPS", false, overlayLaeuft, nichts);
    teil("keystrokes", "Keystrokes", false, overlayLaeuft, nichts);
    teil("zoom", "Zoom", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::sichtfeldDa(g); }, spiel::sichtfeldEinhaengen);
    teil("coordinates", "Coordinates", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::ortDa(g); }, spiel::ortEinhaengen);
    teil("clock", "Clock", false, overlayLaeuft, nichts);
    teil("togglekeys", "Toggle Keys", false, overlayLaeuft, nichts);
    const auto lesbar = [overlayLaeuft](welt::Gruppe gruppe) {
        return [=](std::string& g) { return overlayLaeuft(g) && spiel::ortDa(g) && (g = welt::fehler(gruppe)).empty(); };
    };
    teil("armor", "Armor", false, lesbar(welt::Items), spiel::sichtfeldEinhaengen);
    teil("itemcounter", "Item Counter", false, lesbar(welt::Items), spiel::sichtfeldEinhaengen);
    teil("effects", "Effects", false, lesbar(welt::Effekte), spiel::sichtfeldEinhaengen);
    teil("waypoints", "Waypoints", false, lesbar(welt::Sicht), spiel::ansichtEinhaengen);
    teil("minimap", "Minimap", false, lesbar(welt::Karte), spiel::sichtfeldEinhaengen);
    teil("freelook", "Freelook", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::freelookDa(g); }, spiel::freelookEinhaengen);
    teil("freecam", "Freecam", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::freecamDa(g) && (g = welt::fehler(welt::Sicht)).empty(); }, spiel::freecamEinhaengen);
    teil("f3", "F3 Screen", false, lesbar(welt::Sicht), spiel::ortEinhaengen);
    teil("playerlist", "Player List", false, lesbar(welt::Liste), spiel::sichtfeldEinhaengen);
    teil("outline", "Block Outline", false, [lesbar](std::string& g) { return lesbar(welt::Ziel)(g) && spiel::rahmenDa(g); }, spiel::rahmenEinhaengen);
    teil("chunks", "Chunk Borders", false, lesbar(welt::Sicht), spiel::ansichtEinhaengen);
    teil("hitboxes", "Hitboxes", false, [lesbar](std::string& g) { return lesbar(welt::Wesen)(g) && spiel::rahmenDa(g); }, spiel::rahmenEinhaengen);
    teil("health", "Health Indicator", false, lesbar(welt::Leben), spiel::ansichtEinhaengen);
    teil("infobox", "Info Box", false, [lesbar](std::string& g) { return lesbar(welt::Leben)(g) && lesbar(welt::Ziel)(g); }, spiel::ansichtEinhaengen);
    teil("ownname", "Own Name", false, [lesbar](std::string& g) { return lesbar(welt::Wesen)(g) && lesbar(welt::Rolle)(g); }, spiel::ansichtEinhaengen);
    teil("vsync", "Disable VSync", false, overlayLaeuft, nichts);
    teil("food", "Food", false, lesbar(welt::Werte), spiel::sichtfeldEinhaengen);
    teil("worldmap", "World Map", false, lesbar(welt::Karte), spiel::sichtfeldEinhaengen);
    teil("trims", "Armor Trims", false, overlayLaeuft, nichts);
    teil("notes", "Notes", false, overlayLaeuft, nichts);
    teil("calculator", "Calculator", false, overlayLaeuft, [] { std::string g; if (spiel::ortDa(g)) spiel::ortEinhaengen(); });  // rechnet auch ohne Inventar und Ort
    teil("quickleave", "Quick Leave", false, overlayLaeuft, nichts);
    teil("mousetweaks", "Mouse Tweaks", false, overlayLaeuft, nichts);
    teil("trades", "Locked Trades", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::handelDa(g) && (g = welt::fehler(welt::Sicht)).empty(); }, spiel::handelEinhaengen);
    teil("chat", "Chat", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::chatDa(g); }, spiel::chatEinhaengen);
    teil("durability", "Item Durability", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && itemtext::da(g); }, itemtext::einhaengen);
    teil("shulker", "Shulker Preview", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && shulker::da(g); }, shulker::einhaengen);
    teil("crosshair", "Crosshair", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::kreuzDa(g); }, [lesbar] { spiel::kreuzEinhaengen(); if (std::string g; lesbar(welt::Wesen)(g)) spiel::ansichtEinhaengen(); });  // Wesen nur für die Trefferfarbe
    teil("fullbright", "Fullbright", false, [overlayLaeuft](std::string& g) { return overlayLaeuft(g) && spiel::helligkeitDa(g); }, spiel::helligkeitEinhaengen);
    teil("update", "Update Check", false, [](std::string&) { return true; }, [] { update::pruefen([](const std::string& grund) { g_teile->defekt("update", grund); }); });
    g_teile->alleStarten(einst, i->nurKern != 0);
    g_schutz->laeuft();
    menue::bereit();

    // Eigener Faden des Laders: meldet nach 30 s "stabil" und speichert geänderte Einstellungen
    bool gameInput = false;
    for (int takt = 1;; ++takt) {
        Sleep(500);
        if (!gameInput && g_teile->zustand("overlay") == teile::Zustand::An) {
            std::string meldung, grund;
            if (!teile::geschuetzt([&] { gameInput = eingabe::gameInputSperren(meldung); }, grund)) { gameInput = true; meldung = "Eingabe: GameInput-Fehler " + grund; }
            if (takt == 60 && !gameInput) meldung = "Eingabe: GameInput liefert noch keine Maus, wird weiter versucht";
            if (!meldung.empty()) dateien::log(ordner, meldung);
        }
        if (takt == kStabilNachSekunden * 10) for (auto& z : {spiel::diagnose(), welt::diagnose(), overlay::diagnose(), shulker::diagnose(), itemtext::diagnose(), itembilder::diagnose(), eingabe::ziehDiagnose()}) dateien::log(ordner, z);
        if (takt == kStabilNachSekunden * 2) {
            { std::lock_guard s(g_teile->sperre); g_schutz->stabil(); }
            dateien::log(ordner, "Client läuft stabil, " + std::to_string(overlay::bilder()) + " Bilder gezeichnet");
            { dateien::log(ordner, spiel::diagnose()); dateien::log(ordner, welt::diagnose()); }
            if (g_teile->zustand("playscreen") == teile::Zustand::An) dateien::log(ordner, oreui::diagnose());
        }
        json::Wert neu;
        if (menue::zuSpeichern(neu) && !teile::einstellungenSpeichern(ordner, neu)) dateien::log(ordner, "Einstellungen konnten nicht gespeichert werden");
    }
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD grund, void* beimBeenden) {
    if (grund == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(h);
    // Beim Beenden nur reine Windows-Aufrufe: andere Fäden sind hier schon weg
    if (grund == DLL_PROCESS_DETACH && beimBeenden && g_ende[0]) {
        HANDLE f = CreateFileW(g_ende, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
        if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    }
    return TRUE;
}
