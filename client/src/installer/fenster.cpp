// Fenster des Launchers: installieren, aktualisieren, an- und ausschalten, Minecraft starten. Zeichnet mit derselben Leinwand, Schrift und denselben Farben wie das Mod-Menü, nur ohne Grafikkarte.
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include "../client/leinwand.h"
#include "../client/erzeugt/themen.h"
#include "../gemeinsam/dateien.h"
#include "../gemeinsam/optionen.h"
#include "arbeit.h"
#include "module.h"
#include "skins.h"

using namespace design;

namespace {

int g_b = kInstB, g_h = kInstH;  // Launcher: kLaunchB, kLaunchH
constexpr UINT kNeuZeichnen = WM_APP + 1, kSkinsNeu = WM_APP + 2;
const wchar_t* const kSeite = L"https://github.com/Buddy611/basalt-client";

enum class Tun { Nichts, Nachsehen, Installieren, Entfernen, Spielen, An, Aus };
bool schaltet(Tun t) { return t == Tun::An || t == Tun::Aus; }

// Wird vom Arbeits-Thread geschrieben und vom Fenster gelesen
std::mutex g_sperre;
struct Stand { arbeit::Lage lage; Tun tun = Tun::Nachsehen, zuletzt = Tun::Nachsehen; std::string meldung; bool schlecht = false, gut = false; float anteil = 0; bool ohneUpdate = false, launcherNeu = false; } g_stand;
HWND g_w;
Leinwand g_l;
std::vector<DWORD> g_bild, g_grund;
int g_mal = 1;
float g_mx = -1, g_my = -1, g_dx = -1, g_dy = -1;  // Maus und wo sie gedrückt wurde
std::function<void()> g_danach;  // Folge eines Klicks, wird erst nach dem Zeichnen ausgeführt
bool g_launcher = false, g_mitLauncher = true, g_gewaehlt = false;  // läuft als Launcher. Im Installer: Haken gesetzt, vom Nutzer angefasst
enum Seite { kSpielen, kProfile, kSkins, kNeues, kOptionen };
int g_seite = kSpielen;
float g_rollen = 0, g_rollenMax = 0, g_listeRollen = 0, g_listeMax = 0;  // Liste = Versionen links im Changelog
arbeit::Profile g_profile; bool g_profilAuf = false; float g_profilRollen = 0, g_profilMax = 0;  // Auswahl auf der Seite Play
size_t g_fassung = 0, g_profilWahl = 0;  // Versionen und Profile links in der Liste  // dort gewählte Version
int g_thema = 0; unsigned g_farbe = kAkzent;              // wie in der Mod eingestellt
std::wstring g_skinOrdner;  // aufgeschlagener Ordner, leer = ganz oben
skins::Stand g_skins; std::string g_wahl, g_name;         // g_wahl = angesehener Skin, leer = der aus Minecraft
std::string g_hinweis; bool g_hinweisSchlecht = false;    // Antwort auf den letzten Klick bei Skins und Einstellungen
float g_dreh = -.45f, g_ziehX = 0; Rechteck g_figurOrt;                // Figur mit der Maus drehen
bool g_klick = false, g_hand = false, g_sicher = false, g_datenWeg = false, g_letzteFrage = false, g_allesWeg = false;  // g_sicher = „Uninstall“ wurde einmal geklickt, g_datenWeg = Haken dazu, g_allesWeg = so wird gerade entfernt

void neu() { if (g_w) PostMessageW(g_w, kNeuZeichnen, 0, 0); }
void fortschritt(const char* was, float a) { { std::lock_guard s(g_sperre); g_stand.meldung = was; g_stand.anteil = a; } neu(); }

bool neuer(const arbeit::Lage& l) { return l.drauf && l.netzFehler.empty() && !l.neu.empty() && l.alt != l.neu; }

// Nur für client/test/installerfenster.py und teilen/test.sh: aufschreiben statt öffnen
bool oeffnen(const std::wstring& was) {
    wchar_t test[MAX_PATH];
    if (const DWORD n = GetEnvironmentVariableW(L"BC_LINKS", test, MAX_PATH); n && n < MAX_PATH) {
        FILE* d = nullptr;
        if (!_wfopen_s(&d, test, L"a") && d) { fwprintf(d, L"%ls\n", was.c_str()); fclose(d); }
        if (g_w) { InvalidateRect(g_w, nullptr, FALSE); Sleep(60); SendMessageW(g_w, WM_NULL, 0, 0); }  // auch Windows wartet beim Öffnen auf unser Fenster
        return true;
    }
    return reinterpret_cast<INT_PTR>(ShellExecuteW(g_w, L"open", was.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
}
void launcherOeffnen() {
    const std::wstring p = arbeit::launcherOrt();
    if (!p.empty()) oeffnen(p);
}
void spielen() {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool ok = oeffnen(L"shell:AppsFolder\\Microsoft.MinecraftUWP_8wekyb3d8bbwe!Game") || oeffnen(L"minecraft:");
    if (SUCCEEDED(com)) CoUninitialize();
    if (!ok) throw std::runtime_error("Windows could not open Minecraft. Start it from the Start menu.");
}

void ausfuehren(Tun t) {
    std::string fehler;
    arbeit::Lage l;
    bool ohneUpdate;
    { std::lock_guard s(g_sperre); l = g_stand.lage; ohneUpdate = g_stand.ohneUpdate; }
    try {
        if (t == Tun::Installieren) {
            if (!l.netzFehler.empty()) l = arbeit::nachsehen();  // vielleicht geht das Internet jetzt
            const bool mit = !g_launcher && g_mitLauncher && !arbeit::launcherOrt().empty();
            arbeit::installieren(l, fortschritt);
            if (!g_launcher) {
                arbeit::ohneLauncher(l, !mit);
                if (mit) arbeit::launcherAnlegen();
                else if (!l.an) arbeit::schalten(l, true);  // ohne Launcher gäbe es keinen Schalter mehr
            }
        } else if (t == Tun::Entfernen) arbeit::entfernen(l, g_allesWeg, fortschritt);
        else if (schaltet(t)) arbeit::schalten(l, t == Tun::An);
        else if (t == Tun::Spielen) {
            if (l.an && neuer(l) && !ohneUpdate) arbeit::installieren(l, fortschritt);  // klappt es nicht, startet der nächste Klick ohne Update
            fortschritt("Opening Minecraft...", 1);
            spielen();
        }
    } catch (const std::exception& e) { fehler = e.what(); }
    arbeit::Lage nachher = arbeit::nachsehen();
    bool erneuert = false;
    if (g_launcher && t != Tun::Entfernen) try { erneuert = arbeit::launcherErneuern(nachher); } catch (const std::exception&) {}  // klappt beim nächsten Öffnen
    bool rueber;
    {
    std::lock_guard s(g_sperre);
    g_stand.lage = std::move(nachher);
    g_stand.launcherNeu = g_stand.launcherNeu || erneuert;
    if (!g_launcher && !g_gewaehlt) g_mitLauncher = !g_stand.lage.ohneLauncher;
    rueber = !g_launcher && t == Tun::Installieren && fehler.empty() && g_stand.lage.launcher && g_mitLauncher && g_w;
    g_stand.tun = Tun::Nichts;
    g_stand.anteil = 0;
    g_stand.schlecht = !fehler.empty();
    if (t != Tun::Nachsehen && !schaltet(t)) g_stand.ohneUpdate = t == Tun::Spielen && (!fehler.empty() || ohneUpdate);
    g_stand.gut = fehler.empty() && t != Tun::Nachsehen;
    g_stand.meldung = !fehler.empty() ? fehler : t == Tun::Installieren ? (l.an ? "Done. Press Right Shift in the game to open the menu." : "Done. Basalt Client is still switched off.")
                    : t == Tun::Entfernen ? g_allesWeg ? "Basalt Client and all its data have been removed. Minecraft is back to normal." : "Basalt Client has been removed. Minecraft is back to normal. Your settings and profiles stay saved."
                    : t == Tun::Spielen ? (l.an ? "Press Right Shift in the game to open the menu." : "Without Basalt Client, because it is switched off.")
                    : t == Tun::An ? "It loads the next time Minecraft starts." : t == Tun::Aus ? "Minecraft now starts without the mod and without Basalt UI. Your settings stay saved." : "";
    }
    if (rueber) { launcherOeffnen(); PostMessageW(g_w, WM_CLOSE, 0, 0); }  // ab jetzt geht alles dort. Nie mit g_sperre: Windows wartet beim Öffnen auf unser Fenster, das Fenster auf die Sperre
}
void starten(Tun t) {
    g_hinweis.clear(); g_profilAuf = false;
    { std::lock_guard s(g_sperre); g_stand.tun = g_stand.zuletzt = t; g_stand.meldung = t == Tun::Nachsehen ? "Checking for updates..." : "Starting..."; g_stand.schlecht = g_stand.gut = false; g_stand.anteil = 0; }
    std::thread([t] { ausfuehren(t); if (g_w && g_launcher) PostMessageW(g_w, kSkinsNeu, 0, 0); neu(); }).detach();
    neu();
}

// ---------- Skins und Farbthema ----------
void skinsLesen() {
    std::wstring spiel;
    { std::lock_guard s(g_sperre); spiel = g_stand.lage.spiel; }
    g_skins = skins::lesen(spiel);
    g_profile = arbeit::profile();
}
bool g_bewegung = true, g_winBewegung = true;  // aus, wenn Windows oder die Mod Animationen abgeschaltet hat
void aussehenNehmen(const arbeit::Aussehen& a) { g_bewegung = g_winBewegung && a.bewegung; }
void farbeLesen() {
    const auto a = arbeit::aussehen();
    aussehenNehmen(a);
    g_thema = 0;
    for (int i = 0; i < kThemenZahl; ++i) if (a.thema == kThemen[i].id) g_thema = i;
    g_farbe = a.farbe;
}
void ordnerZeigen(const std::wstring& o) { g_skinOrdner = o; g_rollen = 0; g_hinweis.clear(); neu(); }
void ordnerOeffnen() {  // im Explorer: neue Ordner, umbenennen, verschieben
    try { oeffnen(skins::ort(g_skinOrdner)); } catch (const std::exception& e) { g_hinweis = e.what(); g_hinweisSchlecht = true; neu(); }
}
template <class F> void skinTun(F&& f) {
    try { g_hinweis = f(); g_hinweisSchlecht = false; } catch (const std::exception& e) { g_hinweis = e.what(); g_hinweisSchlecht = true; }
    skinsLesen();
    neu();
}
void skinDazu(const std::wstring& datei) { skinTun([&] { g_wahl = skins::hinzu(datei, g_skinOrdner); g_seite = kSkins; return g_skins.bereit ? "Added. Click \"Wear\" to use it." : ""; }); }
void skinWaehlen() {
    if (const std::wstring test = dateien::umgebung(L"BC_WAEHLE"); !test.empty()) return skinDazu(test);
    std::wstring datei;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    {
        Microsoft::WRL::ComPtr<IFileOpenDialog> d;
        Microsoft::WRL::ComPtr<IShellItem> i;
        const COMDLG_FILTERSPEC art{L"Minecraft skin (PNG)", L"*.png"};
        PWSTR p = nullptr;
        // Mit OneDrive gibt es oft zwei „Desktop“. Der, den man wirklich sieht, steht links ganz oben und ist beim ersten Mal offen
        auto platz = [&](REFKNOWNFOLDERID id, bool erster) {
            Microsoft::WRL::ComPtr<IShellItem> o;
            if (FAILED(SHGetKnownFolderItem(id, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(&o)))) return true;
            d->AddPlace(o.Get(), FDAP_TOP);
            if (erster) d->SetDefaultFolder(o.Get());
            return true;
        };
        const GUID merke{0x5b0f2c61, 0x3d1e, 0x4a77, {0x9c, 0x28, 0x61, 0xd4, 0x0e, 0xb5, 0x7a, 0x13}};  // eigener zuletzt benutzter Ordner, der alte zeigte noch auf OneDrive
        if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&d))) && SUCCEEDED(d->SetClientGuid(merke)) && platz(FOLDERID_Downloads, false) && platz(FOLDERID_Desktop, true) && SUCCEEDED(d->SetFileTypes(1, &art)) && SUCCEEDED(d->SetTitle(L"Choose a skin")) && SUCCEEDED(d->Show(g_w)) &&
            SUCCEEDED(d->GetResult(&i)) && SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH, &p))) { datei = p; CoTaskMemFree(p); }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    if (!datei.empty()) skinDazu(datei);
}
void grundMalen();
void profilZeigen() {  // auf der Seite „Profiles“ das aktive aufschlagen
    const auto q = std::find(g_profile.namen.begin(), g_profile.namen.end(), g_profile.an);
    g_profilWahl = q == g_profile.namen.end() ? 0 : static_cast<size_t>(q - g_profile.namen.begin()) + 1;
}
void profilWaehlen(const std::string& name, bool spielen) {
    g_profilAuf = false;
    bool gut = true;
    if (name != g_profile.an) try { arbeit::profilWaehlen(name); g_hinweis.clear(); } catch (const std::exception& e) { g_hinweis = e.what(); g_hinweisSchlecht = true; gut = false; }
    g_profile = arbeit::profile();
    farbeLesen(); grundMalen(); neu();  // das Farbthema gehört zum Profil
    if (gut && spielen) starten(Tun::Spielen);
}
void themaWaehlen(int i) {
    try { arbeit::thema(kThemen[i].id, kThemen[i].akzent); g_hinweis = "Saved. The game uses it the next time it starts."; g_hinweisSchlecht = false; }
    catch (const std::exception& e) { g_hinweis = e.what(); g_hinweisSchlecht = true; }
    farbeLesen(); grundMalen(); neu();
}

// ---------- Bausteine ----------
constexpr int kSkinPlaetze = 256;  // Kacheln je Ordner, so viele Köpfe passen in den Streifen des großen Bildes
enum Knopf { kZu, kKlein, kHaupt, kAnAus, kGitHub, kMelden, kFeedback, kReparieren, kWegKnopf, kHaken, kTragen, kSkinWeg, kDazu, kReiterKnopf, kProfilNehmen = kReiterKnopf + 5, kProfilStart, kThemaKnopf, kSkinKnopf = kThemaKnopf + kThemenZahl, kProfilFeld = kSkinKnopf + kSkinPlaetze, kSkinOrdner, kProfilKnopf, kStartKnopfProfil = kProfilKnopf + 9, kKnopfZahl = kStartKnopfProfil + 9 };
float g_ueber[kKnopfZahl], g_balken = 0, g_tStand = 1;  // laufende Übergänge, 0 bis 1
float g_tSeite = 1, g_deckSeite = 1, g_tListe = 0, g_tAn = 0, g_reiter = 0, g_reiterWeg = 1;  // Seite kommt herein, Profil-Liste, Schalter, Feld in der Leiste
float* g_rollt = nullptr;  // weiches Rollen: hier fehlt noch g_rollRest
float g_rollRest = 0;
std::string g_standAlt;
float g_dt = 0;          // Sekunden seit dem letzten Bild
bool g_laeuft = false;   // ein Übergang ist noch nicht fertig

void naeher(float& v, float ziel, float dauer) {
    const float d = g_bewegung ? g_dt / dauer : 10;
    v = v < ziel ? std::min(ziel, v + d) : std::max(ziel, v - d);
    g_laeuft = g_laeuft || v != ziel;
}
Farbe akz(float a) { return hex(g_farbe, a); }
Farbe ton(unsigned c, float a = 1) { return hex(toenen(c, kThemen[g_thema]), a); }  // Grautöne im Farbthema, wie Minecrafts Menüs
Farbe logoTon() { const Farbe f = ton(0x8A8A8A); constexpr float g = 0x8A / 255.f; return {f.r / g, f.g / g, f.b / g, 1}; }  // färbt das graue Logo wie das Farbthema, Werte über 1 begrenzt punkt()
bool ueber(Rechteck r) { return r.drin(g_mx, g_my); }
// ruhe = Deckkraft ohne Maus. Gedrückt = eingedrückt; es zählt nur, wenn Drücken und Loslassen auf demselben Knopf liegen
bool knopf(int nr, const std::string& s, Rechteck r, float ruhe = kKnopf, bool geht = true, float mal = 2) {
    const bool u = geht && ueber(r), tief = u && r.drin(g_dx, g_dy);
    if (!g_klick) naeher(g_ueber[nr], u ? 1.f : 0.f, kZeit * .6f);
    const float t = geht ? g_ueber[nr] : 0;
    g_l.platte(r, !geht ? kKarteAus : akz(tief ? kKarteAn : ruhe + (kKnopfHover - ruhe) * t), false, !geht || tief);
    if (t > 0) g_l.flaeche(r, {}, grau(1, t), kRahmen);
    if (tief) r.y += 2;
    Farbe f = kText;
    if (!geht) f.a = kInhaltAus;
    if (nr == kZu) kreuz(g_l, r, f);
    else if (nr == kKlein) g_l.flaeche({r.x + r.b / 2 - 7, r.y + r.h / 2 + 4, 14, 2}, f);
    else mitte(g_l, s, r, true, mal, f);
    g_hand = g_hand || u;
    return g_klick && tief;
}
void feld(const char* name, const std::string& wert, Rechteck r, Farbe f) {
    g_l.platte(r, kGrube, false, true);
    g_l.text(name, r.x + 14, r.y + 20, true, 1, kNeben);
    g_l.text(wert, r.x + 14, r.y + 46, true, 2, f);
}
void oeffne(const std::wstring& url) {
    g_danach = [url] { oeffnen(url); };
}
void rollbalken(Rechteck innen, float ganz, float& rollen, float& hoechstens) {
    hoechstens = std::max(0.f, ganz - innen.h);
    rollen = std::clamp(rollen, 0.f, hoechstens);
    if (hoechstens <= 0) return;
    const float h = std::max(30.f, innen.h * innen.h / ganz);
    g_l.flaeche({innen.x + innen.b - 6, innen.y + (innen.h - h) * rollen / hoechstens, 4, h}, akz(.8f));
}
// Zwei weiche Formen, die nur rechnen() kennt: runder Lichtschein und Verlauf von oben (voll) nach unten (weg)
void weichesStueck(Rechteck r, Farbe f, float art) { g_l.flaeche(r, f); g_l.stuecke.back().extra[2] = art; }
void schein(float x, float y, float halb, Farbe f) { weichesStueck({x - halb, y - halb, 2 * halb, 2 * halb}, f, 8); }
void verlauf(Rechteck r, Farbe f, bool vonUnten = false) { weichesStueck(r, f, vonUnten ? 10.f : 9.f); }
void schild(const std::string& s, float x, float y, Farbe f) {  // kleines farbiges Schild
    f.a = .5f;
    const Rechteck r{x, y, g_l.breite(s, true, 1) + 16, 20};
    g_l.platte(r, f, false);
    mitte(g_l, s, r, true, 1, kWeiss);
}
Rechteck zuOrt() { return {static_cast<float>(g_b) - kInnen - 34, (kInstKopfH - 34) / 2, 34, 34}; }
Rechteck kleinOrt() { const Rechteck z = zuOrt(); return {z.x - 44, z.y, 34, 34}; }

// Ein Symbol, ein kurzer Stand, ein Satz dazu
struct Anzeige { const atlas::Bild& bild; std::string titel, text; Farbe farbe = kText; };
Anzeige anzeige(const Stand& s, bool aktuell, bool update) {
    const auto& l = s.lage;
    const bool weg = s.zuletzt == Tun::Entfernen;
    if (s.tun == Tun::Nachsehen) return {atlas::zoom, "Checking for updates", "Looking for the latest version on GitHub..."};
    if (s.tun != Tun::Nichts) return {weg ? atlas::java : atlas::laden, weg ? "Uninstalling" : schaltet(s.tun) ? s.tun == Tun::An ? "Switching on" : "Switching off" : s.tun == Tun::Spielen && !(update && l.an) ? "Starting Minecraft" : update ? "Updating" : aktuell ? "Repairing" : "Installing", s.meldung};
    if (s.schlecht) return {atlas::warnung, weg ? "Uninstall failed" : schaltet(s.zuletzt) ? "Could not switch" : s.zuletzt == Tun::Spielen ? "Could not start" : "Installation failed", s.meldung, kDefekt};
    if (s.launcherNeu) return {atlas::laden, "The launcher was updated", "Close it and open it again to use the new version.", kNeu};
    if (s.gut) return {atlas::schild, weg ? "Uninstalled" : s.zuletzt == Tun::Spielen ? "Minecraft is starting" : s.zuletzt == Tun::Aus ? "Basalt Client is off" : s.zuletzt == Tun::An ? "Basalt Client is on" : "Ready to play", s.meldung, s.zuletzt == Tun::Aus ? kAus : kGut};
    if (l.spiel.empty()) return {atlas::warnung, "Minecraft was not found", "Install \"Minecraft for Windows\" from the Xbox app first.", kDefekt};
    if (l.drauf && !l.an) return {atlas::schild, "Basalt Client is off", "Minecraft starts without the mod and without Basalt UI. Your settings stay saved.", kAus};
    if (!l.netzFehler.empty()) return l.drauf && g_launcher ? Anzeige{atlas::warnung, "Could not check for updates", "You can still play with the installed version.", kNeu} : Anzeige{atlas::warnung, "GitHub is not reachable", l.netzFehler, kDefekt};
    if (!l.ist.empty() && !l.fuer.empty() && l.ist != l.fuer)
        return {atlas::warnung, aktuell ? "Up to date" : update ? "Update available" : "Ready to install", "Made for Minecraft " + l.fuer + ", you have " + l.ist + ". Some parts may not work.", kNeu};
    if (aktuell) return {atlas::schild, "Up to date", "Press Right Shift in the game to open the menu.", kGut};
    return {atlas::laden, update ? "Update available" : "Ready to install", update && g_launcher ? "Play installs it first, then opens Minecraft." : "Close Minecraft first."};
}
// Was die Seiten über den Stand wissen müssen
struct Blick {
    const Stand& s;
    const arbeit::Lage& l = s.lage;
    bool frei = s.tun == Tun::Nichts, sucht = s.tun == Tun::Nachsehen, arbeitet = !frei && !sucht, update = neuer(l), aktuell = l.drauf && !l.neu.empty() && l.alt == l.neu;
};
void versionen(const Blick& k, float x, float y, float b, bool nebeneinander) {
    const auto& l = k.l;
    const float fb = nebeneinander ? std::floor((b - 2 * kAbstand) / 3) : b, dx = nebeneinander ? fb + kAbstand : 0, dy = nebeneinander ? 0 : kInstFeldH + kAbstand;
    const bool passt = l.ist.empty() || l.fuer.empty() || l.ist == l.fuer;
    feld("Installed", k.sucht ? "..." : l.drauf ? l.alt : "None", {x, y, fb, kInstFeldH}, k.sucht || !l.drauf ? kNeben : k.aktuell ? kGut : kText);
    feld("Latest", k.sucht ? "..." : l.neu.empty() ? "Unknown" : l.neu, {x + dx, y + dy, fb, kInstFeldH}, k.sucht || l.neu.empty() ? kNeben : k.update ? kNeu : kText);
    feld("Minecraft", k.sucht ? "..." : l.spiel.empty() ? "Not found" : l.ist.empty() ? "Unknown" : l.ist, {x + 2 * dx, y + 2 * dy, nebeneinander ? b - 2 * dx : b, kInstFeldH}, k.sucht || l.ist.empty() ? kNeben : passt ? kText : kNeu);
}
// Ein Knopf, der immer das Passende tut. Beim Arbeiten steht dort der Fortschritt
void hauptKnopf(const Blick& k, Rechteck r) {
    const auto& [s, l, frei, sucht, arbeitet, update, aktuell] = k;
    if (arbeitet && !schaltet(s.tun)) {
        if (!g_klick) { if (s.anteil < g_balken) g_balken = s.anteil; naeher(g_balken, std::min(1.f, s.anteil), 1); }
        g_ueber[kHaupt] = 0;
        g_l.platte(r, kGrube, false, true);
        if (const float voll = std::round((r.b - 8) * g_balken); voll >= 12) g_l.platte({r.x + 4, r.y + 4, voll, r.h - 8}, akz(kKnopf), false);
        mitte(g_l, std::to_string(std::lround(g_balken * 100)) + "%", r, true, 3, kWeiss);
        return;
    }
    g_balken = 0;
    const bool spielt = g_launcher && l.drauf, nochmal = frei && (l.spiel.empty() || (!l.netzFehler.empty() && !spielt)), weg = g_launcher && !l.drauf && s.gut && s.zuletzt == Tun::Entfernen;
    const Tun tat = nochmal ? Tun::Nachsehen : spielt ? Tun::Spielen : Tun::Installieren;
    const char* name = !frei ? "Please wait" : weg ? "Close" : nochmal ? "Try again" : spielt ? "Play" : !l.drauf ? "Install" : update ? "Update" : g_mitLauncher && !l.launcher ? "Install Launcher" : "Repair";
    const bool klick = knopf(kHaupt, "", r, kKnopf, frei, 3), tief = frei && ueber(r) && r.drin(g_dx, g_dy), pfeil = spielt && frei;
    if (frei) verlauf({r.x + 2, r.y + 4, r.b - 4, r.h / 2}, grau(1, .13f));
    Rechteck o = r;
    if (tief) o.y += 2;
    Farbe f = kWeiss;
    if (!frei) f.a = kInhaltAus;
    if (pfeil) { const float tb = g_l.breite(name, true, 3); g_l.symbol(atlas::spielen_klein, std::round(o.x + (o.b - tb - 40) / 2), o.y + 16, 1, f); o.x += 20; }
    mitte(g_l, name, o, true, 3, f);
    if (klick) g_danach = [tat, weg] { if (weg) PostMessageW(g_w, WM_CLOSE, 0, 0); else starten(tat); };
}
bool hakenZeile(const char* s, bool an, float x, float y, bool geht) {  // true = angeklickt
    const Rechteck h{x, y, 24, 24}, zeile{x, y, 34 + g_l.breite(s, false, 2), 24};
    const bool u = geht && ueber(zeile);
    g_l.platte(h, an ? akz(kKnopf) : kGrube, u, true);
    if (an) g_l.bild(atlas::haken, h.x + 4, h.y + 4, 1, kWeiss);
    g_l.text(s, x + 34, y + 18, false, 2, u ? kWeiss : kText);
    g_hand = g_hand || u;
    return g_klick && u && zeile.drin(g_dx, g_dy);
}
// Deinstallieren braucht einen zweiten Klick, jeder andere Klick nimmt die Rückfrage zurück. Der Haken für die Daten ist jedes Mal erst aus,
// mit ihm kommt noch eine letzte Frage. Ein Doppelklick beantwortet sie nicht
void wegKnopf(const Blick& k, Rechteck r, float mal, float hx, float hy) {
    bool haken = false;
    if (g_sicher && k.frei) {
        haken = hakenZeile("Also delete all my data", g_datenWeg, hx, hy, true);
        g_l.text(g_letzteFrage ? "Last question: click again and all your data is gone" : "Settings, profiles, waypoints, notes, maps and skins", hx, hy + 46, true, 1, g_datenWeg ? kDefekt : kNeben);
    }
    const bool weg = knopf(kWegKnopf, !g_sicher ? "Uninstall" : g_letzteFrage ? "Yes, delete all" : g_datenWeg ? "Delete everything?" : "Really uninstall?", r, kStartKnopf, k.frei && k.l.drauf, mal);
    if (!g_klick) return;
    static ULONGLONG gefragt = 0;
    if (haken) { g_datenWeg = !g_datenWeg; g_letzteFrage = false; return; }
    if (weg && g_sicher && g_datenWeg && !g_letzteFrage) { g_letzteFrage = true; gefragt = GetTickCount64(); return; }
    if (weg && g_letzteFrage && GetTickCount64() - gefragt < 600) return;
    g_letzteFrage = false;
    const bool alles = std::exchange(g_datenWeg, false);
    g_sicher = weg && !g_sicher;
    if (weg && !g_sicher) g_danach = [alles] { g_allesWeg = alles; starten(Tun::Entfernen); };
}
void fensterKnoepfe(const Blick& k) {
    if (knopf(kZu, "", zuOrt(), kKnopf, !k.arbeitet)) g_danach = [] { PostMessageW(g_w, WM_CLOSE, 0, 0); };  // nie mitten im Kopieren
    if (knopf(kKlein, "", kleinOrt())) g_danach = [] { ShowWindow(g_w, SW_MINIMIZE); };
}
constexpr const char* kHinweis = "Unofficial. Not affiliated with Mojang or Microsoft";

// ---------- Launcher ----------
constexpr float kReiterB = 102, kInhaltX = kReiterB + kInnen, kInhaltB = kLaunchB - kInhaltX - kInnen, kUnten = kLaunchH - kInnen;
constexpr int kFigurB = 300, kFigurH = 320, kKopfX = 640;  // im großen Bild: links die Figur, ab kKopfX die Gesichter
constexpr float kFigurMal = 8.6f;
std::vector<std::uint32_t> g_figurBild(1024 * 640), g_figurTeil(kFigurB * kFigurH);
const skins::Skin* skinVon(const std::string& n) {
    if (!n.empty()) for (auto& q : g_skins.alle) if (q.name == n) return &q;
    return &g_skins.minecraft;
}
void figur(const skins::Skin& s, float mx, float unten, float mal = kFigurMal) {  // unten = Fußsohle
    const float kx = g_mx < 0 ? 0 : std::clamp((g_mx - mx) / 420, -.8f, .8f), ky = g_mx < 0 ? 0 : std::clamp((g_my - (unten - 28 * mal)) / 420, -.45f, .45f);  // der Kopf schaut zur Maus
    skins::malen(s, g_dreh, .16f, kx, ky, mal, g_figurTeil.data(), kFigurB, kFigurH);
    for (int y = 0; y < kFigurH; ++y) std::copy_n(&g_figurTeil[static_cast<size_t>(y) * kFigurB], kFigurB, &g_figurBild[static_cast<size_t>(y) * 1024]);
    g_l.gross = g_figurBild.data();
    g_figurOrt = {mx - kFigurB / 2.f, unten - kFigurH / 2.f - 16 * mal, kFigurB, kFigurH};
    g_l.grossbild(g_figurOrt, {0, 0, kFigurB, kFigurH}, {});
}
// Kulisse: hinten eine Wand aus Säulen, Licht in der Farbe des Themas, vorn das Podest für die Figur
void saeule(float x, float oben, float b, float unten, unsigned farbe, float licht) {
    const Rechteck r{x, oben, b, unten - oben};
    if (r.h <= 0) return;
    g_l.flaeche(r, ton(farbe), grau(0, .55f), 2);
    g_l.flaeche({x + 2, oben + 2, std::round(b * .3f), r.h - 2}, grau(1, .045f * licht));
    g_l.flaeche({x + std::round(b * .7f), oben + 2, b - std::round(b * .7f) - 2, r.h - 2}, grau(0, .20f));
    g_l.flaeche({x + 2, oben + 2, b - 4, 7}, grau(1, .16f * licht));  // Deckfläche
    for (float y = oben + 40; y < unten; y += 46 + static_cast<float>((static_cast<int>(x) * 7 + static_cast<int>(oben)) % 25)) g_l.flaeche({x + 2, y, b - 4, 2}, grau(0, .16f));  // Querrisse
}
void kulisse(Rechteck r) {
    const float mx = r.x + r.b / 2, unten = r.y + r.h - 2;
    const Rechteck in{r.x + 2, r.y + 2, r.b - 4, r.h - 4};
    g_l.schnittSetzen(in);
    const auto streu = [](int i, int n) { unsigned h = static_cast<unsigned>(i + 40) * 2654435761u; h ^= h >> 15; return static_cast<float>(h % static_cast<unsigned>(n)); };
    const auto mulde = [&](float x) { const float d = std::min(1.f, std::abs(x - mx) / (r.b / 2)); return d * d; };  // in der Mitte niedrig, außen hoch
    for (int i = -12; i < 12; ++i) { const float x = mx + static_cast<float>(i) * 38; saeule(x, unten - 120 - 190 * mulde(x + 19) - streu(i, 46), 38, unten, 0x2A2A2C, .5f); }
    verlauf(in, grau(0, .35f));
    schein(mx, r.y + r.h * .50f, 250, akz(.42f));
    for (int i = -9; i < 9; ++i) { const float x = mx + static_cast<float>(i) * 50; if (std::abs(x + 25 - mx) > 120) saeule(x, unten - 20 - 130 * mulde(x + 25) - streu(i + 60, 34), 50, unten, 0x39393C, .9f); }
    static constexpr float hoch[]{30, 44, 56, 56, 56, 40, 26};
    for (int i = 0; i < 7; ++i) saeule(mx + (static_cast<float>(i) - 3.5f) * 44, unten - hoch[i], 44, unten, i % 2 ? 0x4A4A4D : 0x525256, 1.3f);
    verlauf({in.x, unten - 90, in.b, 90}, grau(0, .45f), true);
    g_l.schnittWeg();
}
void namensschild(float mx, float y, float p) {  // Name im Spiel über der Figur
    const std::string name = g_name.empty() ? "Player" : g_name;
    const float b = g_l.breite(name, true, p) + 14 * p, h = 8 + 11 * p;
    g_l.platte({std::round(mx - b / 2), y, b, h}, grau(0, .5f), false, true);
    mitte(g_l, name, {std::round(mx - b / 2), y, b, h}, true, p, kWeiss);
}
void seiteSpielen(const Blick& k) {
    const auto& l = k.l;
    const float x = kInhaltX, b = kInhaltB, mx = x + b / 2;
    // Bühne
    const Rechteck r{x, kInstKopfH + 12, b, 390};
    kulisse(r);
    g_l.platte(r, {}, false, true);
    const float boden = r.y + r.h - 4;
    const auto& haut = *skinVon(g_skins.an);
    if (!haut.bild.p.empty()) { for (float h : {34.f, 26.f}) g_l.flaeche({mx - h, boden - 53, 2 * h, 6}, grau(0, .28f)); figur(haut, mx, boden - 50); }
    else g_l.bild(atlas::logo, mx - 24, r.y + 190, 1, logoTon());
    namensschild(mx, r.y + 14, 2);
    if (g_skins.eigen && g_skins.an.empty()) g_l.text("Your character from Minecraft cannot be shown here", r.x + 14, r.y + r.h - 14, true, 1, kNeben);

    // Stand links, Play in der Mitte, Schalter rechts
    const float y = r.y + r.h + kAbstand, sb = 236;
    const Rechteck pf{x, y, sb, kInstKnopfH};
    if (knopf(kProfilFeld, "", pf, kStartKnopf, k.frei && l.drauf)) g_danach = [] { g_profilAuf = true; g_tListe = 0; g_profilRollen = 0; g_profile = arbeit::profile(); neu(); };
    g_l.text("Profile", pf.x + 14, pf.y + 22, true, 1, kNeben);
    g_l.text(einzeile(g_l, g_profile.an.empty() ? "None" : g_profile.an, sb - 60), pf.x + 14, pf.y + 48, false, 2, g_profile.an.empty() ? kNeben : kWeiss);
    for (int i = 0; i < 5; ++i) g_l.flaeche({pf.x + sb - 34 + static_cast<float>(i) * 2, pf.y + 36 - static_cast<float>(i) * 2, 18 - static_cast<float>(i) * 4, 2}, kText);  // Pfeil nach oben
    hauptKnopf(k, {x + sb + kAbstand, y, b - 2 * (sb + kAbstand), kInstKnopfH});
    const Rechteck a{x + b - sb, y, sb, kInstKnopfH};
    const bool an = l.drauf && l.an;
    if (knopf(kAnAus, "", a, kStartKnopf, k.frei && l.drauf)) g_danach = [an] { starten(an ? Tun::Aus : Tun::An); };
    g_l.text("Basalt Client", a.x + 14, a.y + 22, true, 1, kNeben);
    g_l.text(an ? "On" : "Off", a.x + 14, a.y + 48, true, 2, an ? kGut : kNeben);
    const Rechteck bahn{a.x + a.b - 14 - 52, a.y + (a.h - 26) / 2, 52, 26};
    Farbe voll = kGut; voll.a = .55f;
    if (!g_klick) naeher(g_tAn, an ? 1.f : 0.f, kZeit);
    const float t = weich(g_tAn);
    g_l.platte(bahn, kGrube, false, true);
    voll.a *= t;
    if (t > 0) g_l.flaeche(bahn, voll);
    g_l.platte({bahn.x + std::round((bahn.b - 24) * t), bahn.y, 24, 26}, akz(1), false);

    // Ein Satz zum Stand
    const Anzeige w = g_hinweis.empty() ? anzeige(k.s, k.aktuell, k.update) : Anzeige{atlas::warnung, "Could not switch", g_hinweis, kDefekt};
    if (w.titel + w.text != g_standAlt) { g_standAlt = w.titel + w.text; g_tStand = 0; }
    if (!g_klick) naeher(g_tStand, 1, kZeit);
    const Rechteck z{x, y + kInstKnopfH + kAbstand, b, kUnten - y - kInstKnopfH - kAbstand};
    g_l.platte(z, akz(kStartKnopf), false);
    g_l.flaeche({z.x + 4, z.y + 4, 4, z.h - 10}, w.farbe);
    g_l.deck = weich(g_tStand) * g_deckSeite;
    const auto& zeichen = &w.bild == &atlas::warnung ? atlas::warnung_klein : &w.bild == &atlas::schild ? atlas::schild_klein : &w.bild == &atlas::zoom ? atlas::zoom_klein : atlas::laden_klein;
    g_l.symbol(zeichen, z.x + 24, z.y + 18, 1, w.farbe);
    g_l.text(w.titel, z.x + 74, z.y + 26, true, 2, w.farbe);
    absatz(g_l, w.text, z.x + 74, z.y + 47, b - 90, 2, kText);
    g_l.deck = g_deckSeite;
}
// Liste über dem Profil-Feld: Klick wählt aus, der Pfeil rechts wählt aus und startet Minecraft gleich damit
void profilListe(const Blick& k) {
    const int zahl = static_cast<int>(g_profile.namen.size()) + 1, sicht = std::min(zahl, 7);
    const float zh = 44, b = 330, h = static_cast<float>(sicht) * zh + 48 + (zahl == 1 ? 40 : 0), unten = kInstKopfH + 12 + 390 + kAbstand - 6;
    const Rechteck r{kInhaltX, unten - h, b, h};
    if (!g_klick) naeher(g_tListe, 1, kZeit);
    g_l.deck = weich(g_tListe);
    g_l.platte(r, ton(0x232325), false);
    g_l.text("Start with a profile", r.x + 14, r.y + 26, true, 1, kNeben);
    const Rechteck in{r.x + 6, r.y + 40, b - 12, static_cast<float>(sicht) * zh};
    g_l.schnittSetzen(in);
    const int erste = static_cast<int>(g_profilRollen / zh);
    for (int i = 0; i < sicht; ++i) {
        const int nr = std::min(erste + i, zahl - 1);
        const std::string name = nr ? g_profile.namen[static_cast<size_t>(nr) - 1] : "";
        const bool an = name == g_profile.an;
        const float zy = in.y + static_cast<float>(i) * zh, rand = zahl > sicht ? 12.f : 0.f;
        const Rechteck z{in.x, zy, in.b - 48 - rand, zh - 4}, p{in.x + in.b - 44 - rand, zy, 44, zh - 4};
        if (knopf(kProfilKnopf + i, "", z, an ? kKnopf : kStartKnopf)) g_danach = [name] { profilWaehlen(name, false); };
        if (an) g_l.flaeche({z.x + 4, z.y + 4, 4, z.h - 10}, kWeiss);
        g_l.text(einzeile(g_l, nr ? name : "No profile", z.b - 28), z.x + 18, z.y + 26, false, 2, an ? kWeiss : kText);
        if (knopf(kStartKnopfProfil + i, "", p, kStartKnopf, k.frei)) g_danach = [name] { profilWaehlen(name, true); };
        g_l.symbol(atlas::spielen_klein, p.x + 6, p.y + 4, 1, kText);
    }
    g_l.schnittWeg();
    rollbalken(in, static_cast<float>(zahl) * zh, g_profilRollen, g_profilMax);
    if (zahl == 1) absatz(g_l, "Create profiles in the game: Right Shift, then Profiles.", r.x + 14, in.y + in.h + 14, b - 28, 2, kNeben);
    if (g_klick && !g_danach) g_danach = [] { g_profilAuf = false; neu(); };  // daneben geklickt
    g_l.deck = 1;
}
void hinweisZeile(float x, float y, float b, const std::string& sonst) {
    absatz(g_l, g_hinweis.empty() ? sonst : g_hinweis, x, y, b, 3, g_hinweis.empty() ? kNeben : g_hinweisSchlecht ? kDefekt : kGut);
}
void seiteSkins(const Blick& k) {
    const float x = kInhaltX, y = kInstKopfH + 12, rb = 260, lb = kInhaltB - rb - kAbstand;
    const std::string gewaehlt = g_wahl;
    const auto& haut = *skinVon(gewaehlt);
    const bool eigen = !haut.name.empty(), an = g_skins.an == haut.name;
    // Liste
    const Rechteck r{x, y, lb, kUnten - y};
    g_l.platte(r, kGrube, false, true);
    const Rechteck innen{r.x + 2, r.y + 2, r.b - 4, r.h - 4};
    g_l.schnittSetzen(innen);
    const float kb = 124, kh = 128, spalten = 4, luecke = 10, rand = (lb - 12 - spalten * kb - (spalten - 1) * luecke) / 2;
    // Kacheln: Hinzufügen, dann ganz oben Minecraft und die Ordner, in einem Ordner der Weg zurück, zuletzt die Skins von hier
    if (std::find(g_skins.ordner.begin(), g_skins.ordner.end(), g_skinOrdner) == g_skins.ordner.end()) g_skinOrdner.clear();
    struct Kachel { const skins::Skin* skin = nullptr; std::wstring ordner; };
    std::vector<Kachel> kacheln(1);
    if (g_skinOrdner.empty()) { kacheln.push_back({&g_skins.minecraft, {}}); for (auto& o : g_skins.ordner) kacheln.push_back({nullptr, o}); }
    else kacheln.emplace_back();
    for (auto& s : g_skins.alle) if (s.ordner == g_skinOrdner) kacheln.push_back({&s, {}});
    const int zahl = static_cast<int>(std::min<size_t>(kacheln.size(), kSkinPlaetze));
    const float ganz = 24 + std::ceil(static_cast<float>(zahl) / spalten) * (kh + luecke);
    for (int i = 0; i < zahl; ++i) {
        const Rechteck q{x + rand + static_cast<float>(i % 4) * (kb + luecke), y + 14 + static_cast<float>(i / 4) * (kh + luecke) - g_rollen, kb, kh};
        if (q.y > r.y + r.h || q.y + q.h < r.y) continue;
        const bool sichtbar = innen.drin(g_mx, g_my);
        if (!i) {
            if (knopf(kDazu, "", q, kStartKnopf, k.frei) && sichtbar) g_danach = skinWaehlen;
            g_l.flaeche({q.x + kb / 2 - 14, q.y + 48, 28, 4}, kText); g_l.flaeche({q.x + kb / 2 - 2, q.y + 36, 4, 28}, kText);
            mitte(g_l, "Add Skin", {q.x, q.y + 92, kb, 24}, true, 1, kText);
            continue;
        }
        if (!kacheln[static_cast<size_t>(i)].skin) {  // Ordner oder zurück
            const std::wstring& o = kacheln[static_cast<size_t>(i)].ordner;
            if (knopf(kSkinKnopf + i, "", q, kStartKnopf) && sichtbar) g_danach = [o] { ordnerZeigen(o); };
            const float mx = q.x + kb / 2, oy = q.y + 26;
            g_l.flaeche({mx - 30, oy, 26, 8}, kPlatteRand); g_l.flaeche({mx - 30, oy + 6, 60, 42}, kPlatteRand);
            g_l.flaeche({mx - 28, oy + 2, 22, 6}, hex(0x8C8C8E)); g_l.flaeche({mx - 28, oy + 8, 56, 38}, hex(0x6E6E70)); g_l.flaeche({mx - 28, oy + 8, 56, 2}, hex(0xB4B4B6));
            if (o.empty()) { g_l.flaeche({mx - 12, oy + 25, 26, 4}, kWeiss); for (int j = 0; j < 4; ++j) g_l.flaeche({mx - 16 + static_cast<float>(j) * 4, oy + 25 - static_cast<float>(j) * 3, 4, 4 + static_cast<float>(j) * 6}, kWeiss); }
            std::string n = neustart::utf8(o);
            n = umbruch(g_l, n, kb - 14, 1)[0];
            const auto drin = std::count_if(g_skins.alle.begin(), g_skins.alle.end(), [&](const auto& s) { return s.ordner == o; });
            mitte(g_l, o.empty() ? "Back" : n, {q.x, q.y + 84, kb, 20}, false, 1, kText);
            if (!o.empty()) mitte(g_l, std::to_string(drin) + (drin == 1 ? " skin" : " skins"), {q.x, q.y + 102, kb, 20}, true, 1, std::any_of(g_skins.alle.begin(), g_skins.alle.end(), [&](const auto& s) { return s.ordner == o && s.name == g_skins.an; }) ? kGut : kNeben);
            continue;
        }
        const auto& s = *kacheln[static_cast<size_t>(i)].skin;
        const bool gew = s.name == haut.name;
        if (knopf(kSkinKnopf + i, "", q, gew ? kKnopf : kStartKnopf) && sichtbar) g_danach = [n = s.name] { g_wahl = n; g_hinweis.clear(); neu(); };
        if (gew) g_l.flaeche(q, {}, kWeiss, kRahmen);
        if (const auto kopf = skins::kopf(s); !kopf.p.empty()) {
            const int px = kKopfX + i % 8 * 8, py = i / 8 * 8;
            for (int zy = 0; zy < 8; ++zy) std::copy_n(&kopf.p[static_cast<size_t>(zy) * 8], 8, &g_figurBild[static_cast<size_t>(py + zy) * 1024 + static_cast<size_t>(px)]);
            g_l.gross = g_figurBild.data();
            g_l.flaeche({q.x + kb / 2 - 34, q.y + 14, 68, 68}, kPlatteRand);
            g_l.grossbild({q.x + kb / 2 - 32, q.y + 16, 64, 64}, {static_cast<float>(px), static_cast<float>(py), 8, 8}, {});
        }
        mitte(g_l, s.name.empty() ? "Minecraft" : s.name, {q.x, q.y + 84, kb, 20}, true, 1, kText);
        if (s.name == g_skins.an) mitte(g_l, "Wearing", {q.x, q.y + 102, kb, 20}, true, 1, kGut);
    }
    rollbalken(innen, ganz, g_rollen, g_rollenMax);
    g_l.schnittWeg();

    if (!g_skinOrdner.empty()) g_l.text(umbruch(g_l, "> " + neustart::utf8(g_skinOrdner), 200, 1)[0], kInhaltX + g_l.breite("Skins", true, 3) + 16, kInstKopfH / 2 + 10, false, 2, kNeben);
    if (knopf(kSkinOrdner, "Open Folder", {x + lb - 150, kInstKopfH / 2 - 17, 150, 34}, kStartKnopf, true, 1)) g_danach = ordnerOeffnen;

    // Vorschau
    const float rx = x + lb + kAbstand;
    const Rechteck v{rx, y, rb, 312};
    kulisse(v);
    g_l.platte(v, {}, false, true);
    if (!haut.bild.p.empty()) figur(haut, rx + rb / 2, v.y + v.h - 26, 7.6f);  // oben ist Platz für den Namen
    namensschild(rx + rb / 2, v.y + 8, 1);
    float by = v.y + v.h + kAbstand;
    if (knopf(kTragen, an ? "Wearing" : "Wear", {rx, by, rb, 44}, kKnopf, k.frei && !an && g_skins.bereit)) g_danach = [n = haut.name] { skinTun([n] { skins::tragen(n); return n.empty() ? "Your Minecraft skin is back the next time Minecraft starts." : "Saved. It shows the next time Minecraft starts."; }); };
    by += 44 + 8;
    if (knopf(kSkinWeg, "Remove", {rx, by, rb, 36}, kStartKnopf, k.frei && eigen, 1)) g_danach = [n = haut.name] { skinTun([n] { skins::entfernen(n); g_wahl = g_skins.an == n ? "" : g_skins.an; return "The skin is in the recycle bin."; }); };
    if (g_hinweis.empty() && !g_skins.bereit) absatz(g_l, "Only once: open the Dressing Room in Minecraft, import any skin as a Classic Skin and wear it. Wait a minute, close Minecraft, then \"Wear\" works here.", rx, by + 60, rb, 7, kText);
    else hinweisZeile(rx, by + 60, rb, eigen ? "Drag the figure to turn it." : "The skin you chose in Minecraft.");
}
constexpr float kListeB = 196;
std::string datumSchoen(const std::string& d) {  // 2026-12-28 -> 28 Dec 2026
    static constexpr const char* kMonat[]{"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const int m = d.size() == 10 ? std::atoi(d.c_str() + 5) : 0;
    return m < 1 || m > 12 ? d : std::to_string(std::atoi(d.c_str() + 8)) + " " + kMonat[m - 1] + " " + d.substr(0, 4);
}
// Links die Versionen, rechts nur die gewählte: je Punkt eine Karte, Name oben, Erklärung darunter
void seiteNeues(const Blick& k) {
    const auto& liste = k.l.neues;
    const Rechteck links{kInhaltX, kInstKopfH + 12, kListeB, kUnten - kInstKopfH - 12}, rechts{links.x + kListeB + kAbstand, links.y, kInhaltB - kListeB - kAbstand, links.h};
    g_l.platte(links, kGrube, false, true);
    g_l.platte(rechts, kGrube, false, true);
    if (liste.empty()) { mitte(g_l, k.sucht ? "Loading..." : "The changelog needs an internet connection", rechts, false, 2, kNeben); return; }
    const auto da = std::find_if(liste.begin(), liste.end(), [&](const auto& n) { return n.version == k.l.alt; });
    const size_t alt = da == liste.end() ? 0 : static_cast<size_t>(da - liste.begin()), zahl = std::min<size_t>(liste.size(), 40);  // davor stehen die neueren
    g_fassung = std::min(g_fassung, zahl - 1);

    const Rechteck li{links.x + 2, links.y + 2, links.b - 4, links.h - 4};
    g_l.schnittSetzen(li);
    for (size_t i = 0; i < zahl; ++i) {
        const Rechteck r{li.x + 6, li.y + 6 + static_cast<float>(i) * 58 - g_listeRollen, li.b - 18, 52};
        if (r.y > li.y + li.h || r.y + r.h < li.y) continue;
        const bool an = i == g_fassung;
        if (knopf(kSkinKnopf + static_cast<int>(i), "", r, an ? kKnopf : kStartKnopf) && li.drin(g_mx, g_my)) g_danach = [i] { g_fassung = i; g_rollen = 0; neu(); };
        if (an) g_l.flaeche({r.x + 4, r.y + 6, 4, r.h - 14}, akz(1));
        g_l.text(liste[i].version, r.x + 18, r.y + 24, true, 2, an ? kWeiss : kText);
        g_l.text(datumSchoen(liste[i].datum), r.x + 18, r.y + 41, true, 1, kNeben);
        if (da != liste.end() && i <= alt) g_l.flaeche({r.x + r.b - 20, r.y + 14, 8, 8}, i == alt ? kGut : kNeu, kPlatteRand, 1);  // grün = installiert, gelb = noch nicht
    }
    rollbalken(li, static_cast<float>(zahl) * 58 + 10, g_listeRollen, g_listeMax);
    g_l.schnittWeg();

    const auto& n = liste[g_fassung];
    const float x = rechts.x + 18, b = rechts.b - 36 - 8;
    g_l.text("Version " + n.version, x, rechts.y + 36, true, 3, kWeiss);
    if (da != liste.end() && g_fassung <= alt) schild(g_fassung == alt ? "Installed" : "Not installed yet", x + g_l.breite("Version " + n.version, true, 3) + 16, rechts.y + 17, g_fassung == alt ? kGut : kNeu);
    const std::string d = datumSchoen(n.datum);
    g_l.text(d, rechts.x + rechts.b - 18 - g_l.breite(d, true, 1), rechts.y + 31, true, 1, kNeben);
    g_l.flaeche({rechts.x + 2, rechts.y + 52, rechts.b - 4, 2}, akz(kLinie));
    const Rechteck in{rechts.x + 2, rechts.y + 54, rechts.b - 4, rechts.h - 56};
    g_l.schnittSetzen(in);
    float y = in.y + 14 - g_rollen;
    Farbe farbe = akz(1);
    for (auto& p : n.punkte) {
        if (p.starts_with("#")) {
            const std::string art = p.substr(1);
            farbe = art == "New" ? kGut : art == "Fixed" ? kNeu : hex(0x4F8EFF);
            if (y > in.y + 20) y += 8;
            schild(art, x, y, farbe);
            y += 28;
            continue;
        }
        const size_t t = p.find(": ");
        const bool kopf = t != std::string::npos && t <= 32;
        std::string text = kopf ? p.substr(t + 2) : p;
        if (kopf && !text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] = static_cast<char>(text[0] - 32);
        const auto zeilen = umbruch(g_l, text, b - 34, 8);
        const float h = 22 + (kopf ? 22 : 0) + static_cast<float>(zeilen.size() - 1) * 18 + 12;
        const Rechteck r{x, y, b, h};
        g_l.platte(r, akz(.12f), false);
        g_l.flaeche({r.x + 4, r.y + 4, 4, r.h - 10}, farbe);
        if (kopf) g_l.text(p.substr(0, t), r.x + 20, r.y + 23, true, 2, kWeiss);
        absatz(g_l, text, r.x + 20, r.y + (kopf ? 45.f : 22.f), b - 34, 8, kopf ? kNeben : kText);
        y += h + 8;
    }
    rollbalken(in, y + g_rollen - in.y + 8, g_rollen, g_rollenMax);
    g_l.schnittWeg();
}
// Links alle Profile, rechts was im gewählten an und aus ist
void seiteProfile(const Blick& k) {
    const Rechteck links{kInhaltX, kInstKopfH + 12, 230, kUnten - kInstKopfH - 12}, rechts{links.x + links.b + kAbstand, links.y, kInhaltB - links.b - kAbstand, links.h};
    g_l.platte(links, kGrube, false, true);
    g_l.platte(rechts, kGrube, false, true);
    auto& liste = g_profile;
    if (liste.inhalt.size() != liste.namen.size() + 1) return;
    g_profilWahl = std::min(g_profilWahl, liste.namen.size());
    auto teilAn = [](const arbeit::ProfilInhalt& p, const ModulName& q) {
        const json::Wert *t = p.client.finde("teile"), *w = t ? t->finde(q.id) : nullptr;
        return w ? w->wahr("an", q.standard) : q.standard;
    };
    auto schalterAn = [](const arbeit::ProfilInhalt& p, const ModulName& q) { const json::Wert* a = p.client.finde("aussehen"); return p.ui && a && a->wahr(q.id); };
    auto themaVon = [](const arbeit::ProfilInhalt& p) { const json::Wert* a = p.client.finde("aussehen"); if (a) for (int i = 0; i < kThemenZahl; ++i) if (a->text("thema") == kThemen[i].id) return i; return 0; };
    auto zahlAn = [&](const arbeit::ProfilInhalt& p) { int n = 0; for (auto& q : kModule) n += teilAn(p, q); for (auto& q : kPackSchalter) n += schalterAn(p, q); return n; };

    const Rechteck li{links.x + 2, links.y + 2, links.b - 4, links.h - 4};
    g_l.schnittSetzen(li);
    for (size_t i = 0; i < liste.inhalt.size(); ++i) {
        const Rechteck r{li.x + 6, li.y + 6 + static_cast<float>(i) * 58 - g_listeRollen, li.b - 18, 52};
        if (r.y > li.y + li.h || r.y + r.h < li.y) continue;
        const bool offen = i == g_profilWahl, aktiv = (i ? liste.namen[i - 1] : "") == liste.an;
        if (knopf(kSkinKnopf + static_cast<int>(i % 40), "", r, offen ? kKnopf : kStartKnopf) && li.drin(g_mx, g_my)) g_danach = [i] { g_profilWahl = i; g_rollen = 0; g_hinweis.clear(); neu(); };
        if (offen) g_l.flaeche({r.x + 4, r.y + 6, 4, r.h - 14}, akz(1));
        g_l.text(einzeile(g_l, i ? liste.namen[i - 1] : "No profile", r.b - 50), r.x + 18, r.y + 24, false, 2, offen ? kWeiss : kText);
        g_l.text(i ? std::to_string(zahlAn(liste.inhalt[i])) + " on" : "Current settings", r.x + 18, r.y + 41, true, 1, kNeben);
        if (aktiv) g_l.flaeche({r.x + r.b - 20, r.y + 14, 8, 8}, kGut, kPlatteRand, 1);
    }
    rollbalken(li, static_cast<float>(liste.inhalt.size()) * 58 + 10, g_listeRollen, g_listeMax);
    g_l.schnittWeg();

    const auto& p = liste.inhalt[g_profilWahl];
    const std::string name = g_profilWahl ? liste.namen[g_profilWahl - 1] : "";
    const bool aktiv = name == liste.an;
    const float x = rechts.x + 18, b = rechts.b - 36 - 8;
    g_l.text(einzeile(g_l, name.empty() ? "No profile" : name, b - 250), x, rechts.y + 38, false, 2, kWeiss);
    if (aktiv) schild("Active", x + std::min(b - 250, g_l.breite(name.empty() ? "No profile" : name, false, 2)) + 14, rechts.y + 20, kGut);
    const float rx = rechts.x + rechts.b - 14;
    if (knopf(kProfilStart, "Play", {rx - 92, rechts.y + 9, 92, 38}, kKnopf, k.frei && k.l.drauf)) g_danach = [name] { g_seite = kSpielen; profilWaehlen(name, true); };
    if (!aktiv && knopf(kProfilNehmen, "Use", {rx - 178, rechts.y + 9, 80, 38}, kStartKnopf, k.frei && k.l.drauf)) g_danach = [name] { profilWaehlen(name, false); };
    g_l.flaeche({rechts.x + 2, rechts.y + 56, rechts.b - 4, 2}, akz(kLinie));

    const Rechteck in{rechts.x + 2, rechts.y + 58, rechts.b - 4, rechts.h - 60};
    g_l.schnittSetzen(in);
    float y = in.y + 14 - g_rollen;
    if (!g_hinweis.empty()) { absatz(g_l, g_hinweis, x, y + 12, b, 3, g_hinweisSchlecht ? kDefekt : kGut); y += 62; }
    if (liste.namen.empty()) { absatz(g_l, "You have no profiles yet. Create one in the game: Right Shift, then Profiles.", x, y + 12, b, 2, kNeben); y += 46; }
    // Allgemeines in einer Zeile
    const int thema = themaVon(p);
    const std::pair<const char*, std::string> oben[]{{"Theme", kThemen[thema].name}, {"Basalt UI", p.ui ? "On" : "Off"}, {"Server Safe", p.client.wahr("serverSicher") ? "On" : "Off"}, {"Game settings", g_profilWahl ? (p.minecraft ? "Saved" : "Not saved") : "Current"}};
    const float ob = (b - 3 * 8) / 4;
    for (int i = 0; i < 4; ++i) {
        const Rechteck r{x + static_cast<float>(i) * (ob + 8), y, ob, 50};
        g_l.platte(r, akz(.12f), false);
        g_l.text(oben[i].first, r.x + 10, r.y + 18, true, 1, kNeben);
        const float vor = i ? 0.f : 18.f;
        if (!i) g_l.flaeche({r.x + 10, r.y + 27, 12, 12}, hex(kThemen[thema].akzent), kPlatteRand, 1);
        g_l.text(oben[i].second, r.x + 10 + vor, r.y + 39, false, 2, oben[i].second == "On" ? kGut : oben[i].second == "Off" ? kNeben : kText);
    }
    y += 64;
    for (const bool an : {true, false}) {
        std::vector<const ModulName*> teile;
        for (auto& q : kModule) if (teilAn(p, q) == an) teile.push_back(&q);
        for (auto& q : kPackSchalter) if (schalterAn(p, q) == an) teile.push_back(&q);
        if (teile.empty()) continue;
        schild((an ? "On  " : "Off  ") + std::to_string(teile.size()), x, y, an ? kGut : kNeben);
        y += 28;
        const float kb = (b - 8) / 2;
        for (size_t i = 0; i < teile.size(); ++i) {
            const Rechteck r{x + static_cast<float>(i % 2) * (kb + 8), y + static_cast<float>(i / 2) * 46, kb, 40};
            if (r.y > in.y + in.h || r.y + r.h < in.y) continue;
            g_l.platte(r, akz(an ? .22f : .06f), false);
            g_l.symbol(*teile[i]->bild, r.x + 8, r.y + 3, 1, an ? kWeiss : grau(.95f, .35f));
            g_l.text(teile[i]->name, r.x + 50, r.y + 26, false, 2, an ? kText : kNeben);
        }
        y += static_cast<float>((teile.size() + 1) / 2) * 46 + 10;
    }
    rollbalken(in, y + g_rollen - in.y + 4, g_rollen, g_rollenMax);
    g_l.schnittWeg();
}
void seiteEinstellungen(const Blick& k) {
    const float x = kInhaltX, b = kInhaltB;
    float y = kInstKopfH + 34;
    const auto titel = [&](const char* t, const std::string& neben) { g_l.text(t, x, y, true, 2, kWeiss); g_l.text(neben, x + g_l.breite(t, true, 2) + 14, y, false, 2, kNeben); y += 14; };
    titel("Theme", "The same colors as in the game");
    const float tb = (b - 3 * kAbstand) / 4;
    for (int i = 0; i < kThemenZahl; ++i) {
        const Rechteck r{x + static_cast<float>(i % 4) * (tb + kAbstand), y + static_cast<float>(i / 4) * 64, tb, 52};
        if (knopf(kThemaKnopf + i, "", r, kStartKnopf, k.frei)) g_danach = [i] { themaWaehlen(i); };
        g_l.platte({r.x + 12, r.y + 12, 28, 28}, hex(kThemen[i].akzent), false);
        g_l.text(kThemen[i].name, r.x + 54, r.y + 33, true, 2, kText);
        if (i == g_thema) g_l.flaeche(r, {}, kWeiss, kRahmen);
    }
    y += 128 + 22;
    titel("Installation", "");
    versionen(k, x, y, b, true);
    y += kInstFeldH + kAbstand;
    const float hb = (b - kAbstand) / 2;
    if (knopf(kReparieren, k.update ? "Update" : k.l.drauf ? "Repair" : "Install", {x, y, hb, 44}, kStartKnopf, k.frei && !k.l.spiel.empty())) g_danach = [] { g_seite = kSpielen; starten(Tun::Installieren); };
    const bool fragt = g_sicher && k.frei;
    wegKnopf(k, {x + hb + kAbstand, y, hb, 44}, 2, x, y + 56);
    y += 44 + 34 + (fragt ? 64 : 0);
    titel("Help", "");
    const float db = (b - 2 * kAbstand) / 3;
    if (knopf(kGitHub, "GitHub", {x, y, db, 44}, kStartKnopf)) oeffne(kSeite);
    if (knopf(kMelden, "Report a problem", {x + db + kAbstand, y, db, 44}, kStartKnopf)) oeffne(std::wstring(kSeite) + L"/issues");
    // Öffnet einen vorbereiteten Eintrag auf GitHub. Abgeschickt wird erst dort, vom Nutzer selbst
    if (knopf(kFeedback, "Give feedback", {x + 2 * (db + kAbstand), y, db, 44}, kStartKnopf)) oeffne(std::wstring(kSeite) + L"/issues/new?title=Feedback%3A%20&body=What%20do%20you%20like%3F%0A%0A%0AWhat%20would%20you%20change%20or%20add%3F%0A%0A");
    y += 44 + 24;
    if (g_hinweis.empty()) g_l.text(kHinweis, x, y, true, 1, kNeben); else hinweisZeile(x, y, b, "");
}
void launcherZeichnen(const Blick& k) {
    static constexpr struct { const atlas::Bild* bild; const char *name, *titel; } reiter[]{{&atlas::spielen, "Play", "Play"}, {&atlas::liste, "Profiles", "Profiles"}, {&atlas::profil, "Skins", "Skins"}, {&atlas::notiz, "Changelog", "Changelog"}, {&atlas::zahnrad, "Settings", "Settings"}};
    g_l.bild(atlas::logo, (kReiterB - 48) / 2, 14, 1, logoTon());
    // Wie die Leiste im Mod-Menü (`fenster` in menue.cpp): nur der gewählte Eintrag hat ein Feld, es rutscht mit
    if (!g_klick) naeher(g_reiter, static_cast<float>(g_seite), kZeit / g_reiterWeg);
    g_l.platte({10, std::round(83 + g_reiter * 86), kReiterB - 20, 80}, akz(kKarteAn), false);
    for (int i = 0; i < 5; ++i) {
        const float y = 92 + static_cast<float>(i) * 86;
        const Rechteck r{2, y - 6, kReiterB - 4, 74};
        const bool an = i == g_seite;
        g_hand = g_hand || ueber(r);
        if (g_klick && ueber(r) && r.drin(g_dx, g_dy)) g_danach = [i] { if (i != g_seite) { g_tSeite = 0; g_reiterWeg = std::max(1.f, std::fabs(static_cast<float>(i) - g_reiter)); } g_seite = i; g_rollen = g_listeRollen = 0; g_fassung = 0; g_hinweis.clear(); if (i == kProfile) { g_profile = arbeit::profile(); profilZeigen(); } if (i == kSkins) { skinsLesen(); g_skinOrdner = skinVon(g_skins.an)->ordner; } g_wahl = g_skins.an; neu(); };
        if (i == kNeues && k.update) g_l.flaeche({r.x + r.b - 22, r.y + 6, 10, 10}, kNeu, kPlatteRand, 1);  // es gibt eine neue Version
        Farbe c = kText;
        if (!an && !ueber(r)) c.a *= kLeisteRuhig;
        g_l.symbol(*reiter[i].bild, 27, y, 1, c);
        mitte(g_l, reiter[i].name, {0, y + 54, kReiterB, 10}, true, 1, c);
    }
    g_l.text(reiter[g_seite].titel, kInhaltX, kInstKopfH / 2 + 10, true, 3, kWeiss);
    g_figurOrt = {};
    // Neue Seite kommt von rechts herein, höchstens um den freien Rand
    if (!g_klick) naeher(g_tSeite, 1, kZeit);
    g_deckSeite = g_l.deck = weich(g_tSeite);
    g_l.ox = std::round((1 - g_deckSeite) * (kInnen - 2)) * g_l.faktor;
    if (g_seite == kSpielen) {
        const std::string v = k.sucht ? "" : !k.l.drauf ? "Not installed" : k.update ? k.l.alt + " > " + k.l.neu : "Version " + k.l.alt;
        g_l.text(v, kInhaltX + g_l.breite("Play", true, 3) + 16, kInstKopfH / 2 + 10, true, 1, k.update ? kNeu : kNeben);
        seiteSpielen(k);
    }
    else if (g_seite == kProfile) seiteProfile(k);
    else if (g_seite == kSkins) seiteSkins(k);
    else if (g_seite == kNeues) seiteNeues(k);
    else seiteEinstellungen(k);
    g_deckSeite = g_l.deck = 1; g_l.ox = 0;
    if (g_klick && g_seite != kOptionen) g_sicher = g_datenWeg = g_letzteFrage = false;
}

// ---------- Installer ----------
constexpr float kSpalteB = 214;
void installerZeichnen(const Blick& k) {
    const auto& [s, l, frei, sucht, arbeitet, update, aktuell] = k;
    // Links: Name und Versionen
    g_l.bild(atlas::logo, (kSpalteB - 96) / 2, 30, 2, logoTon());
    mitte(g_l, "Basalt Client", {0, 136, kSpalteB, 24}, true, 2, kWeiss);
    mitte(g_l, "Installer", {0, 160, kSpalteB, 16}, true, 1, kNeben);
    versionen(k, 16, 192, kSpalteB - 32, false);

    // Rechts: Stand, ein Knopf, Haken
    const float x = kSpalteB + kInnen, b = static_cast<float>(g_b) - x - kInnen;
    float y = kInstKopfH;
    const Anzeige a = anzeige(s, aktuell, update);
    if (a.titel + a.text != g_standAlt) { g_standAlt = a.titel + a.text; g_tStand = 0; }
    if (!g_klick) naeher(g_tStand, 1, kZeit);
    const Rechteck karte{x, y, b, 176};
    g_l.platte(karte, akz(kKarteAn), false);
    g_l.deck = weich(g_tStand);
    g_l.symbol(a.bild, karte.x + 20, karte.y + 20, 1, a.farbe);
    g_l.text(a.titel, karte.x + 84, karte.y + 52, true, 2, kWeiss);
    absatz(g_l, a.text, karte.x + 20, karte.y + 98, b - 40, 4, kText);
    g_l.deck = 1;
    y += karte.h + kAbstand;
    hauptKnopf(k, {x, y, b, kInstKnopfH});
    y += kInstKnopfH + 16;
    const float hy = y;
    if (!(g_sicher && frei)) {  // sonst steht hier der Haken von „Uninstall“
        if (hakenZeile("Install the launcher too", g_mitLauncher, x, y, frei)) g_danach = [] { g_mitLauncher = !g_mitLauncher; g_gewaehlt = true; neu(); };
        g_l.text(g_mitLauncher ? "Play, skins, updates and an on/off switch in one window" : "Without it, open this installer again for updates", x, y + 46, true, 1, kNeben);
    }

    // Unten
    const float ky = static_cast<float>(g_h) - kInnen - 36, kb = (b - 2 * 8) / 3;
    if (l.installer > arbeit::kFassung) {
        const std::string t = "A newer installer is available";
        const Rechteck r{x, ky - 32, g_l.breite(t, false, 2), 24};
        const bool uu = ueber(r);
        g_l.text(t, x, ky - 14, false, 2, uu ? kWeiss : kNeu);
        g_l.flaeche({x, ky - 10, r.b, 2}, uu ? kWeiss : kNeu);
        g_hand = g_hand || uu;
        if (g_klick && uu && r.drin(g_dx, g_dy)) oeffne(std::wstring(kSeite) + L"/releases/latest");
    } else g_l.text(kHinweis, x, ky - 14, true, 1, kNeben);
    if (knopf(kGitHub, "GitHub", {x, ky, kb, 36}, kStartKnopf, true, 1)) oeffne(kSeite);
    if (knopf(kMelden, "Report a problem", {x + kb + 8, ky, kb, 36}, kStartKnopf, true, 1)) oeffne(std::wstring(kSeite) + L"/issues");
    wegKnopf(k, {x + 2 * (kb + 8), ky, kb, 36}, 1, x, hy);
}

void rahmen() {  // ändert sich nie und liegt deshalb im Hintergrund
    const float b = static_cast<float>(g_b), h = static_cast<float>(g_h), s = g_launcher ? kReiterB : kSpalteB;
    g_l.platte({0, 0, b, h}, akz(kFenster), false);
    if (!g_launcher) g_l.flaeche({2, 2, s - 2, h - 4}, grau(0, .22f));
    g_l.flaeche({s, 2, 2, h - 4}, akz(kLinie));
}
void zeichnen() {
    Stand s;
    { std::lock_guard g(g_sperre); s = g_stand; }
    g_hand = g_laeuft = false;
    g_l.beginnen(static_cast<float>(g_b * g_mal), static_cast<float>(g_h * g_mal));
    g_l.faktor = static_cast<float>(g_mal);
    const Blick k{s};
    if (g_profilAuf) { const float x = std::exchange(g_mx, -1.f); fensterKnoepfe(k); g_mx = x; } else fensterKnoepfe(k);
    if (!g_launcher) { installerZeichnen(k); return; }
    if (!g_profilAuf || g_seite != kSpielen) { launcherZeichnen(k); return; }
    const float x = std::exchange(g_mx, -1.f), y = std::exchange(g_my, -1.f);  // unter der offenen Liste reagiert nichts
    launcherZeichnen(k);
    g_mx = x; g_my = y;
    profilListe(k);
}

// ---------- Auf den Bildschirm ----------
const unsigned char* atlasDaten() {
    static const unsigned char* d = [] {
        HRSRC r = FindResourceW(nullptr, L"ATLAS", RT_RCDATA);
        return r && SizeofResource(nullptr, r) == atlas::kGroesse * atlas::kGroesse * 4 ? static_cast<const unsigned char*>(LockResource(LoadResource(nullptr, r))) : nullptr;
    }();
    return d;
}
void punkt(DWORD& ziel, const float f[4], float a) {
    DWORD z = 0;
    for (int i = 0; i < 3; ++i) {
        const float alt = static_cast<float>(ziel >> (16 - 8 * i) & 255);
        z |= static_cast<DWORD>(std::lround(std::clamp(alt + (f[i] * 255 - alt) * a, 0.f, 255.f))) << (16 - 8 * i);
    }
    ziel = z;
}
void rechnen() {  // wie overlay.hlsl, nur auf dem Prozessor
    const int bb = g_b * g_mal, bh = g_h * g_mal;
    g_bild = g_grund;
    const unsigned char* at = atlasDaten();
    for (auto& s : g_l.stuecke) {
        const int x0 = static_cast<int>(s.ort[0]), y0 = static_cast<int>(s.ort[1]), b = static_cast<int>(s.ort[2]), h = static_cast<int>(s.ort[3]), rand = static_cast<int>(s.extra[1]);
        const int sx0 = std::max(0, static_cast<int>(s.schnitt[0])), sy0 = std::max(0, static_cast<int>(s.schnitt[1])), sx1 = std::min(bb, static_cast<int>(s.schnitt[2])), sy1 = std::min(bh, static_cast<int>(s.schnitt[3]));
        for (int y = std::max(sy0, y0); y < std::min(sy1, y0 + h); ++y) for (int x = std::max(sx0, x0); x < std::min(sx1, x0 + b); ++x) {
            DWORD& z = g_bild[static_cast<size_t>(y) * bb + x];
            if (s.extra[2] >= 8) {  // weiche Formen
                const float dx = 2 * (x - x0 + .5f) / b - 1, dy = 2 * (y - y0 + .5f) / h - 1, weit = 1 - dx * dx - dy * dy;
                const float t = s.extra[2] == 8 ? weit <= 0 ? 0 : weit * weit : s.extra[2] == 9 ? (1 - dy) / 2 : (1 + dy) / 2;
                if (t > 0) punkt(z, s.farbe, s.farbe[3] * t);
            } else if (s.extra[2] < .5f) {
                const bool am = rand && (x - x0 < rand || y - y0 < rand || x0 + b - x <= rand || y0 + h - y <= rand);
                const float* f = am ? s.rand : s.farbe;
                if (f[3] > 0) punkt(z, f, f[3]);
            } else if (s.extra[2] == 7) {  // Figur und Gesichter
                if (!g_l.gross) continue;
                const int u = static_cast<int>((s.uv[0] + (s.uv[2] - s.uv[0]) * (x - x0 + .5f) / b) * 1024), v = static_cast<int>((s.uv[1] + (s.uv[3] - s.uv[1]) * (y - y0 + .5f) / h) * 640);
                if (const std::uint32_t c = g_l.gross[static_cast<size_t>(v) * 1024 + static_cast<size_t>(u)]; c >> 24) z = c & 0xFFFFFF;
            } else if (at) {
                const int u = static_cast<int>((s.uv[0] + (s.uv[2] - s.uv[0]) * (x - x0 + .5f) / b) * atlas::kGroesse), v = static_cast<int>((s.uv[1] + (s.uv[3] - s.uv[1]) * (y - y0 + .5f) / h) * atlas::kGroesse);
                const unsigned char* t = at + (static_cast<size_t>(v) * atlas::kGroesse + u) * 4;
                if (t[3]) { const float f[4]{s.farbe[0] * t[0] / 255, s.farbe[1] * t[1] / 255, s.farbe[2] * t[2] / 255, 0}; punkt(z, f, s.farbe[3] * t[3] / 255); }
            }
        }
    }
}
// Ruhiger Grund statt des unscharfen Spielbilds: weiche graue Flecken, selbst gerechnet, darauf der feste Rahmen
void grundMalen() {
    const auto zufall = [](int x, int y) { unsigned h = static_cast<unsigned>(x) * 374761393u + static_cast<unsigned>(y) * 668265263u; h = (h ^ h >> 13) * 1274126177u; return static_cast<float>((h ^ h >> 16) & 1023) / 1023; };
    const auto flecken = [&](float x, float y) {
        const int ix = static_cast<int>(x), iy = static_cast<int>(y);
        float u = x - static_cast<float>(ix), v = y - static_cast<float>(iy);
        u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
        return std::lerp(std::lerp(zufall(ix, iy), zufall(ix + 1, iy), u), std::lerp(zufall(ix, iy + 1), zufall(ix + 1, iy + 1), u), v);
    };
    const int bb = g_b * g_mal, bh = g_h * g_mal;
    g_grund.assign(static_cast<size_t>(bb) * bh, 0);
    const Farbe dunkel = ton(0x1B1B1C), hell = ton(0x3A3A3C);
    for (int y = 0; y < bh; ++y) for (int x = 0; x < bb; ++x) {
        const float px = static_cast<float>(x) / g_mal, py = static_cast<float>(y) / g_mal;
        const float t = .7f * flecken(px / 190, py / 150) + .3f * flecken(px / 70 + 9, py / 60 + 9), k = (zufall(x, y) - .5f) / 255;  // k gegen sichtbare Stufen
        DWORD z = 0;
        for (const auto& [d, h] : {std::pair{dunkel.r, hell.r}, {dunkel.g, hell.g}, {dunkel.b, hell.b}}) z = z << 8 | static_cast<DWORD>(std::lround((std::lerp(d, h, t) + k) * 255));
        g_grund[static_cast<size_t>(y) * bb + x] = z;
    }
    g_l.beginnen(static_cast<float>(bb), static_cast<float>(bh));
    g_l.faktor = static_cast<float>(g_mal);
    rahmen(); rechnen();
    g_grund = g_bild;
}
ULONGLONG g_letztes = 0;
void rolle(float& wert, float um, float hoechstens) {
    if (g_rollt != &wert) g_rollRest = 0;
    g_rollt = &wert;
    g_rollRest = std::clamp(wert + g_rollRest - um, 0.f, std::max(0.f, hoechstens)) - wert;
    if (!g_bewegung) { wert += g_rollRest; g_rollRest = 0; }
    InvalidateRect(g_w, nullptr, FALSE);
}
void malen(HWND w) {
    PAINTSTRUCT p;
    HDC dc = BeginPaint(w, &p);
    const ULONGLONG jetzt = GetTickCount64();
    g_dt = std::min(.04f, static_cast<float>(jetzt - std::exchange(g_letztes, jetzt)) / 1000);  // nach einer Pause nicht springen
    if (g_rollRest != 0) { const float s = std::fabs(g_rollRest) < 1 ? g_rollRest : g_rollRest * (1 - std::exp(-g_dt * 18)); *g_rollt += s; g_rollRest -= s; }
    zeichnen(); rechnen();
    g_laeuft = g_laeuft || g_rollRest != 0;
    if (g_laeuft) SetTimer(w, 1, 15, nullptr); else KillTimer(w, 1);
    BITMAPINFO i{};
    i.bmiHeader = {sizeof i.bmiHeader, g_b * g_mal, -g_h * g_mal, 1, 32, BI_RGB};
    SetDIBitsToDevice(dc, 0, 0, g_b * g_mal, g_h * g_mal, 0, 0, 0, g_h * g_mal, g_bild.data(), &i, DIB_RGB_COLORS);
    EndPaint(w, &p);
}

LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
        case WM_PAINT: malen(w); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_TIMER: case kNeuZeichnen: InvalidateRect(w, nullptr, FALSE); return 0;
        case WM_MOUSEMOVE: {
            TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, w, 0}; TrackMouseEvent(&t);
            g_mx = static_cast<float>(GET_X_LPARAM(b)) / g_mal; g_my = static_cast<float>(GET_Y_LPARAM(b)) / g_mal;
            if ((a & MK_LBUTTON) && g_figurOrt.drin(g_dx, g_dy)) { g_dreh += (g_mx - g_ziehX) * .012f; g_ziehX = g_mx; }
            if (!(a & MK_LBUTTON)) g_dx = g_dy = -1;  // außerhalb losgelassen
            InvalidateRect(w, nullptr, FALSE); return 0;
        }
        case WM_LBUTTONDOWN:
            g_dx = static_cast<float>(GET_X_LPARAM(b)) / g_mal; g_dy = static_cast<float>(GET_Y_LPARAM(b)) / g_mal; g_ziehX = g_dx;
            InvalidateRect(w, nullptr, FALSE); return 0;
        case WM_MOUSELEAVE: g_mx = g_my = -1; InvalidateRect(w, nullptr, FALSE); return 0;
        case WM_LBUTTONUP: {
            // Jeden Klick genau einmal auswerten, außerhalb von WM_PAINT. Öffnen eines Links lässt Windows nebenbei weiterzeichnen
            g_mx = static_cast<float>(GET_X_LPARAM(b)) / g_mal; g_my = static_cast<float>(GET_Y_LPARAM(b)) / g_mal;
            g_rollRest = 0;
            g_klick = true; zeichnen(); g_klick = false; g_dx = g_dy = -1;
            InvalidateRect(w, nullptr, FALSE);
            if (const auto tat = std::exchange(g_danach, nullptr)) tat();
            return 0;
        }
        case WM_NCHITTEST: {  // ohne Windows-Titelleiste: am Kopf ziehen
            POINT p{GET_X_LPARAM(b), GET_Y_LPARAM(b)};
            ScreenToClient(w, &p);
            const float x = static_cast<float>(p.x) / g_mal, y = static_cast<float>(p.y) / g_mal;
            return y < kInstKopfH && !zuOrt().drin(x, y) && !kleinOrt().drin(x, y) && !(g_launcher && x < kReiterB && y >= 80) ? HTCAPTION : HTCLIENT;
        }
        case WM_SETCURSOR: if (LOWORD(b) == HTCLIENT) { SetCursor(LoadCursorW(nullptr, g_hand ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
        case WM_MOUSEWHEEL: if (g_profilAuf) { rolle(g_profilRollen, static_cast<float>(GET_WHEEL_DELTA_WPARAM(a)) / 120 * 44, g_profilMax); return 0; }
            if (g_seite == kNeues || g_seite == kSkins || g_seite == kProfile) { const bool li = g_seite != kSkins && g_mx < kInhaltX + kListeB; float& r = li ? g_listeRollen : g_rollen; rolle(r, static_cast<float>(GET_WHEEL_DELTA_WPARAM(a)) / 120 * 66, li ? g_listeMax : g_rollenMax); } return 0;
        case WM_ACTIVATE: if (LOWORD(a)) aussehenNehmen(arbeit::aussehen());  // vielleicht gerade im Spiel umgestellt
            if (LOWORD(a) && g_launcher && g_seite == kSkins) PostMessageW(w, kSkinsNeu, 0, 0); break;  // im Explorer kann sich etwas geändert haben
        case kSkinsNeu: { const std::string an = g_skins.an; skinsLesen(); if (g_wahl == an) g_wahl = g_skins.an; InvalidateRect(w, nullptr, FALSE); return 0; }
        case WM_DROPFILES: {  // Skin ins Fenster ziehen
            wchar_t p[MAX_PATH];
            const HDROP d = reinterpret_cast<HDROP>(a);
            const bool ok = DragQueryFileW(d, 0, p, MAX_PATH) != 0;
            DragFinish(d);
            if (ok) skinDazu(p);
            return 0;
        }
        case WM_KEYDOWN: if (a == VK_ESCAPE && g_profilAuf) { g_profilAuf = false; InvalidateRect(w, nullptr, FALSE); return 0; }
            if (a == VK_ESCAPE) PostMessageW(w, WM_CLOSE, 0, 0); return 0;
        case WM_CLOSE: {  // nie mitten im Kopieren schließen
            std::lock_guard s(g_sperre);
            if (g_stand.tun != Tun::Nichts && g_stand.tun != Tun::Nachsehen) return 0;
            break;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}

// Ohne Fenster, für teilen/test.sh: --check, --install, --install-mod (ohne Launcher), --remove, --remove-all (auch alle Daten), --on, --off oder --play
int ohneFenster(const std::wstring& was) {
    const auto sage = [](const std::string& s) { DWORD g; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), (s + "\n").c_str(), static_cast<DWORD>(s.size() + 1), &g, nullptr); };
    g_launcher = arbeit::imLauncher();
    ausfuehren(Tun::Nachsehen);
    if (was == L"--install-mod") g_mitLauncher = false;
    g_allesWeg = was == L"--remove-all";
    for (const auto& [name, t] : {std::pair{L"--install", Tun::Installieren}, {L"--install-mod", Tun::Installieren}, {L"--remove", Tun::Entfernen}, {L"--remove-all", Tun::Entfernen}, {L"--on", Tun::An}, {L"--off", Tun::Aus}, {L"--play", Tun::Spielen}}) if (was == name) ausfuehren(t);
    const auto& l = g_stand.lage;
    sage("installed=" + (l.drauf ? l.alt : std::string("no")) + " latest=" + (l.neu.empty() ? "not reachable" : l.neu) + " minecraft=" + l.ist + " on=" + (l.an ? "yes" : "no") + " launcher=" + (l.launcher ? "yes" : "no"));
    if (!g_stand.meldung.empty()) sage(g_stand.meldung);
    return g_stand.schlecht ? 1 : 0;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE ich, HINSTANCE, PWSTR, int) {
    int n = 0;
    wchar_t** a = CommandLineToArgvW(GetCommandLineW(), &n);
    if (a && n > 1 && a[1][0] == L'-') return ohneFenster(a[1]);
    g_launcher = arbeit::imLauncher();
    const wchar_t* const titel = g_launcher ? L"Basalt Client Launcher" : L"Basalt Client Installer";
    wchar_t test[8];
    if (!GetEnvironmentVariableW(L"BC_SPIEL", test, 8)) {
        if (const HWND schon = FindWindowW(L"BasaltClientInstaller", titel)) { ShowWindow(schon, SW_RESTORE); SetForegroundWindow(schon); return 0; }
    }
    if (!g_launcher && !arbeit::launcherOrt().empty() && GetFileAttributesW(arbeit::launcherOrt().c_str()) != INVALID_FILE_ATTRIBUTES) {  // schon installiert: alles Weitere macht der Launcher
        try { arbeit::launcherAnlegen(); } catch (const std::exception&) {}
        launcherOeffnen();
        return 0;
    }
    if (g_launcher) { g_b = kLaunchB; g_h = kLaunchH; g_name = arbeit::spielerName(); }
    BOOL bewegt = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &bewegt, 0);
    g_winBewegung = bewegt;
    farbeLesen();
    const UINT dpi = GetDpiForSystem();
    RECT platz{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &platz, 0);
    g_mal = std::max(1, static_cast<int>(std::lround(dpi / 96.0)));  // nur ganze Stufen, sonst wird die Pixelschrift unscharf
    while (g_mal > 1 && (g_b * g_mal > platz.right - platz.left || g_h * g_mal > platz.bottom - platz.top)) --g_mal;
    grundMalen();

    WNDCLASSEXW k{sizeof k};
    k.style = CS_DROPSHADOW;
    k.lpfnWndProc = proc; k.hInstance = ich; k.lpszClassName = L"BasaltClientInstaller";
    k.hIcon = LoadIconW(ich, MAKEINTRESOURCEW(1)); k.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&k);
    const int b = g_b * g_mal, h = g_h * g_mal;
    g_w = CreateWindowExW(WS_EX_APPWINDOW, k.lpszClassName, titel, WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX, (platz.left + platz.right - b) / 2, (platz.top + platz.bottom - h) / 2, b, h, nullptr, nullptr, ich, nullptr);
    if (!g_w) return 1;
    if (g_launcher) DragAcceptFiles(g_w, TRUE);
    ShowWindow(g_w, SW_SHOWNORMAL);
    starten(Tun::Nachsehen);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
