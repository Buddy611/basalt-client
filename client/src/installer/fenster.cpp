// Fenster des Installers. Zeichnet mit derselben Leinwand, Schrift und denselben Farben wie das Mod-Menü, nur ohne Grafikkarte.
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <utility>
#include "../client/leinwand.h"
#include "arbeit.h"

using namespace design;

namespace {

constexpr int kB = kInstB, kH = kInstH;
constexpr UINT kNeuZeichnen = WM_APP + 1;
const wchar_t* const kSeite = L"https://github.com/Buddy611/basalt-client";

enum class Tun { Nichts, Nachsehen, Installieren, Entfernen };

// Wird vom Arbeits-Thread geschrieben und vom Fenster gelesen
std::mutex g_sperre;
struct Stand { arbeit::Lage lage; Tun tun = Tun::Nachsehen, zuletzt = Tun::Nachsehen; std::string meldung; bool schlecht = false, gut = false; float anteil = 0; } g_stand;
HWND g_w;
Leinwand g_l;
std::vector<DWORD> g_bild, g_grund;
int g_mal = 1;
float g_mx = -1, g_my = -1, g_dx = -1, g_dy = -1;  // Maus und wo sie gedrückt wurde
std::function<void()> g_danach;  // Folge eines Klicks, wird erst nach dem Zeichnen ausgeführt
bool g_klick = false, g_hand = false, g_sicher = false;  // g_sicher = „Uninstall“ wurde einmal geklickt

void neu() { if (g_w) PostMessageW(g_w, kNeuZeichnen, 0, 0); }
void fortschritt(const char* was, float a) { { std::lock_guard s(g_sperre); g_stand.meldung = was; g_stand.anteil = a; } neu(); }

void ausfuehren(Tun t) {
    std::string fehler;
    arbeit::Lage l;
    { std::lock_guard s(g_sperre); l = g_stand.lage; }
    try {
        if (t == Tun::Installieren) {
            if (!l.netzFehler.empty()) l = arbeit::nachsehen();  // vielleicht geht das Internet jetzt
            arbeit::installieren(l, fortschritt);
        } else if (t == Tun::Entfernen) arbeit::entfernen(l, fortschritt);
    } catch (const std::exception& e) { fehler = e.what(); }
    arbeit::Lage nachher = arbeit::nachsehen();
    std::lock_guard s(g_sperre);
    g_stand.lage = std::move(nachher);
    g_stand.tun = Tun::Nichts;
    g_stand.anteil = 0;
    g_stand.schlecht = !fehler.empty();
    g_stand.gut = fehler.empty() && t != Tun::Nachsehen;
    g_stand.meldung = !fehler.empty() ? fehler : t == Tun::Installieren ? "Done. Start Minecraft as usual and press Right Shift to open the menu."
                    : t == Tun::Entfernen ? "Basalt Client has been removed. Minecraft is back to normal." : "";
}
void starten(Tun t) {
    { std::lock_guard s(g_sperre); g_stand.tun = g_stand.zuletzt = t; g_stand.meldung = t == Tun::Nachsehen ? "Checking for updates..." : "Starting..."; g_stand.schlecht = g_stand.gut = false; g_stand.anteil = 0; }
    std::thread([t] { ausfuehren(t); neu(); }).detach();
    neu();
}

// ---------- Bausteine ----------
enum Knopf { kZu, kKlein, kHaupt, kGitHub, kMelden, kWegKnopf, kKnopfZahl };
float g_ueber[kKnopfZahl], g_balken = 0, g_tStand = 1;  // laufende Übergänge, 0 bis 1
std::string g_standAlt;
float g_dt = 0;          // Sekunden seit dem letzten Bild
bool g_bewegung = true;  // aus, wenn Windows Animationen abgeschaltet hat
bool g_laeuft = false;   // ein Übergang ist noch nicht fertig

void naeher(float& v, float ziel, float dauer) {
    const float d = g_bewegung ? g_dt / dauer : 10;
    v = v < ziel ? std::min(ziel, v + d) : std::max(ziel, v - d);
    g_laeuft = g_laeuft || v != ziel;
}
Farbe akz(float a) { return hex(kAkzent, a); }
bool ueber(Rechteck r) { return r.drin(g_mx, g_my); }
// ruhe = Deckkraft ohne Maus. Gedrückt = eingedrückt; es zählt nur, wenn Drücken und Loslassen auf demselben Knopf liegen
bool knopf(Knopf nr, const std::string& s, Rechteck r, float ruhe = kKnopf, bool geht = true, float mal = 2) {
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
    g_danach = [url] {
        wchar_t test[MAX_PATH];  // nur für client/test/installerfenster.py: aufschreiben statt Browser öffnen
        if (const DWORD n = GetEnvironmentVariableW(L"BC_LINKS", test, MAX_PATH); n && n < MAX_PATH) {
            FILE* d = nullptr;
            if (!_wfopen_s(&d, test, L"a") && d) { fwprintf(d, L"%ls\n", url.c_str()); fclose(d); }
        } else ShellExecuteW(g_w, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    };
}

constexpr Rechteck kZuOrt{kB - kInnen - 34, (kInstKopfH - 34) / 2, 34, 34}, kKleinOrt{kZuOrt.x - 44, kZuOrt.y, 34, 34};

// Was oben auf der Karte steht: ein Symbol, ein kurzer Stand, ein Satz dazu
struct Anzeige { const atlas::Bild& bild; std::string titel, text; Farbe farbe = kText; };
Anzeige anzeige(const Stand& s, bool aktuell, bool update) {
    const auto& l = s.lage;
    const bool weg = s.zuletzt == Tun::Entfernen;
    if (s.tun == Tun::Nachsehen) return {atlas::zoom, "Checking for updates", "Looking for the latest version on GitHub..."};
    if (s.tun != Tun::Nichts) return {weg ? atlas::java : atlas::laden, weg ? "Uninstalling" : update ? "Updating" : aktuell ? "Repairing" : "Installing", s.meldung};
    if (s.schlecht) return {atlas::warnung, weg ? "Uninstall failed" : "Installation failed", s.meldung, kDefekt};
    if (s.gut) return {atlas::schild, weg ? "Uninstalled" : "Ready to play", s.meldung, kGut};
    if (l.spiel.empty()) return {atlas::warnung, "Minecraft was not found", "Install \"Minecraft for Windows\" from the Xbox app first.", kDefekt};
    if (!l.netzFehler.empty()) return {atlas::warnung, "GitHub is not reachable", l.netzFehler, kDefekt};
    if (!l.ist.empty() && !l.fuer.empty() && l.ist != l.fuer)
        return {atlas::warnung, aktuell ? "Up to date" : update ? "Update available" : "Ready to install", "Made for Minecraft " + l.fuer + ", you have " + l.ist + ". Some parts may not work.", kNeu};
    if (aktuell) return {atlas::schild, "Up to date", "Press Right Shift in the game to open the menu.", kGut};
    return {atlas::laden, update ? "Update available" : "Ready to install", "Close Minecraft first."};
}

void rahmen() {  // Fenster mit Kopf- und Fußlinie, ändert sich nie und liegt deshalb im Hintergrund
    g_l.platte({0, 0, kB, kH}, akz(kFenster), false);
    g_l.flaeche({2, kInstKopfH - 2, kB - 4, 2}, akz(kLinie));
    g_l.flaeche({2, kH - kFussH, kB - 4, 2}, akz(kLinie));
}

void zeichnen() {
    Stand s;
    { std::lock_guard g(g_sperre); s = g_stand; }
    const auto& l = s.lage;
    const bool frei = s.tun == Tun::Nichts, arbeitet = !frei && s.tun != Tun::Nachsehen;
    const bool findet = !l.spiel.empty(), netz = l.netzFehler.empty(), aktuell = l.drauf && !l.neu.empty() && l.alt == l.neu, update = l.drauf && netz && !l.neu.empty() && !aktuell;
    g_hand = g_laeuft = false;
    g_l.beginnen(static_cast<float>(kB * g_mal), static_cast<float>(kH * g_mal));
    g_l.faktor = static_cast<float>(g_mal);
    const float x = kInnen, b = kB - 2 * kInnen;

    // Kopf
    g_l.bild(atlas::logo, x, (kInstKopfH - 48) / 2, 1, kWeiss);
    const float tx = x + 60;
    g_l.text("Basalt Client", tx, kInstKopfH / 2 + 10, true, 3, kWeiss);
    g_l.text("Installer", tx + g_l.breite("Basalt Client", true, 3) + 12, kInstKopfH / 2 + 10, true, 1, kNeben);
    if (knopf(kZu, "", kZuOrt, kKnopf, !arbeitet)) g_danach = [] { PostMessageW(g_w, WM_CLOSE, 0, 0); };  // nie mitten im Kopieren
    if (knopf(kKlein, "", kKleinOrt)) g_danach = [] { ShowWindow(g_w, SW_MINIMIZE); };

    // Stand
    float y = kInstKopfH + kInnen;
    const Rechteck karte{x, y, b, kInstStandH};
    const Anzeige a = anzeige(s, aktuell, update);
    if (a.titel + a.text != g_standAlt) { g_standAlt = a.titel + a.text; g_tStand = 0; }
    if (!g_klick) naeher(g_tStand, 1, kZeit);
    g_l.platte(karte, akz(kKarteAn), false);
    g_l.deck = weich(g_tStand);
    g_l.symbol(a.bild, karte.x + 24, karte.y + 36, 1, a.farbe);
    const size_t zeilen = umbruch(g_l, a.text, b - 96 - 14, 3).size();
    const float ty = karte.y + 54 - 9 * static_cast<float>(zeilen - 1);  // Text bleibt neben dem Symbol in der Mitte
    g_l.text(a.titel, karte.x + 96, ty, true, 2, kWeiss);
    absatz(g_l, a.text, karte.x + 96, ty + 26, b - 96 - 14, 3, kText);
    g_l.deck = 1;
    y += karte.h + kAbstand;

    // Versionen
    const float fb = std::floor((b - 2 * kAbstand) / 3);
    const bool passt = l.ist.empty() || l.fuer.empty() || l.ist == l.fuer, sucht = s.tun == Tun::Nachsehen;
    feld("Installed", sucht ? "..." : l.drauf ? l.alt : "None", {x, y, fb, kInstFeldH}, sucht || !l.drauf ? kNeben : aktuell ? kGut : kText);
    feld("Latest", sucht ? "..." : l.neu.empty() ? "Unknown" : l.neu, {x + fb + kAbstand, y, fb, kInstFeldH}, sucht || l.neu.empty() ? kNeben : update ? kNeu : kText);
    feld("Minecraft", sucht ? "..." : !findet ? "Not found" : l.ist.empty() ? "Unknown" : l.ist, {x + 2 * (fb + kAbstand), y, b - 2 * (fb + kAbstand), kInstFeldH}, sucht || l.ist.empty() ? kNeben : passt ? kText : kNeu);
    y += kInstFeldH + kAbstand;

    // Ein Knopf, der immer das Passende tut. Beim Arbeiten steht dort der Fortschritt
    const Rechteck haupt{x, y, b, kInstKnopfH};
    const bool nochmal = frei && (!findet || !netz);
    if (arbeitet) {
        if (!g_klick) { if (s.anteil < g_balken) g_balken = s.anteil; naeher(g_balken, std::min(1.f, s.anteil), 1); }
        g_ueber[kHaupt] = 0;
        g_l.platte(haupt, kGrube, false, true);
        if (const float voll = std::round((b - 8) * g_balken); voll >= 12) g_l.platte({x + 4, y + 4, voll, kInstKnopfH - 8}, akz(kKnopf), false);
        mitte(g_l, std::to_string(std::lround(g_balken * 100)) + "%", haupt, true, 3, kWeiss);
    } else {
        g_balken = 0;
        // „Repair“ braucht man selten, deshalb ruhiger
        if (knopf(kHaupt, !frei ? "Please wait" : nochmal ? "Try again" : aktuell ? "Repair" : update ? "Update" : "Install", haupt, aktuell && !nochmal ? kStartKnopf : kKnopf, frei, 3))
            g_danach = [nochmal] { starten(nochmal ? Tun::Nachsehen : Tun::Installieren); };
    }

    // Hinweis über der Fußzeile
    y += kInstKnopfH + 24;
    if (l.installer > arbeit::kFassung) {
        const std::string t = "This installer is outdated. Get the new one";
        const Rechteck r{x, y - 18, g_l.breite(t, false, 2), 24};
        const bool u = ueber(r);
        g_l.text(t, x, y, false, 2, u ? kWeiss : kNeu);
        g_l.flaeche({x, y + 4, r.b, 2}, u ? kWeiss : kNeu);
        g_hand = g_hand || u;
        if (g_klick && u && r.drin(g_dx, g_dy)) oeffne(std::wstring(kSeite) + L"/releases/latest");
    } else g_l.text("Unofficial. Not affiliated with Mojang or Microsoft", x, y, true, 1, kNeben);

    // Fußzeile
    const float ky = kH - kFussH + 7;
    const auto breit = [](const std::string& t) { return g_l.breite(t, true, 2) + 26; };
    const Rechteck git{x, ky, breit("GitHub"), 36}, melden{git.x + git.b + kAbstand, ky, breit("Report a problem"), 36};
    if (knopf(kGitHub, "GitHub", git, kStartKnopf)) oeffne(kSeite);
    if (knopf(kMelden, "Report a problem", melden, kStartKnopf)) oeffne(std::wstring(kSeite) + L"/issues");
    bool weg = false;
    if (frei && l.drauf) {
        const std::string t = g_sicher ? "Really uninstall?" : "Uninstall";
        weg = knopf(kWegKnopf, t, {x + b - breit(t), ky, breit(t), 36}, kStartKnopf);
    }
    if (g_klick) g_sicher = weg && !g_sicher;
    if (weg && !g_sicher) g_danach = [] { starten(Tun::Entfernen); };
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
    const int bb = kB * g_mal, bh = kH * g_mal;
    g_bild = g_grund;
    const unsigned char* at = atlasDaten();
    for (auto& s : g_l.stuecke) {
        const int x0 = static_cast<int>(s.ort[0]), y0 = static_cast<int>(s.ort[1]), b = static_cast<int>(s.ort[2]), h = static_cast<int>(s.ort[3]), rand = static_cast<int>(s.extra[1]);
        for (int y = std::max(0, y0); y < std::min(bh, y0 + h); ++y) for (int x = std::max(0, x0); x < std::min(bb, x0 + b); ++x) {
            DWORD& z = g_bild[static_cast<size_t>(y) * bb + x];
            if (s.extra[2] < .5f) {
                const bool am = rand && (x - x0 < rand || y - y0 < rand || x0 + b - x <= rand || y0 + h - y <= rand);
                const float* f = am ? s.rand : s.farbe;
                if (f[3] > 0) punkt(z, f, f[3]);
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
    const int bb = kB * g_mal, bh = kH * g_mal;
    g_grund.assign(static_cast<size_t>(bb) * bh, 0);
    for (int y = 0; y < bh; ++y) for (int x = 0; x < bb; ++x) {
        const float px = static_cast<float>(x) / g_mal, py = static_cast<float>(y) / g_mal;
        const float t = .7f * flecken(px / 190, py / 150) + .3f * flecken(px / 70 + 9, py / 60 + 9), k = (zufall(x, y) - .5f) / 255;  // k gegen sichtbare Stufen
        DWORD z = 0;
        for (const auto& [d, h] : {std::pair{kInstDunkel.r, kInstHell.r}, {kInstDunkel.g, kInstHell.g}, {kInstDunkel.b, kInstHell.b}}) z = z << 8 | static_cast<DWORD>(std::lround((std::lerp(d, h, t) + k) * 255));
        g_grund[static_cast<size_t>(y) * bb + x] = z;
    }
    g_l.beginnen(static_cast<float>(bb), static_cast<float>(bh));
    g_l.faktor = static_cast<float>(g_mal);
    rahmen(); rechnen();
    g_grund = g_bild;
}
ULONGLONG g_letztes = 0;
void malen(HWND w) {
    PAINTSTRUCT p;
    HDC dc = BeginPaint(w, &p);
    const ULONGLONG jetzt = GetTickCount64();
    g_dt = std::min(.04f, static_cast<float>(jetzt - std::exchange(g_letztes, jetzt)) / 1000);  // nach einer Pause nicht springen
    zeichnen(); rechnen();
    if (g_laeuft) SetTimer(w, 1, 15, nullptr); else KillTimer(w, 1);
    BITMAPINFO i{};
    i.bmiHeader = {sizeof i.bmiHeader, kB * g_mal, -kH * g_mal, 1, 32, BI_RGB};
    SetDIBitsToDevice(dc, 0, 0, kB * g_mal, kH * g_mal, 0, 0, 0, kH * g_mal, g_bild.data(), &i, DIB_RGB_COLORS);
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
            if (!(a & MK_LBUTTON)) g_dx = g_dy = -1;  // außerhalb losgelassen
            InvalidateRect(w, nullptr, FALSE); return 0;
        }
        case WM_LBUTTONDOWN:
            g_dx = static_cast<float>(GET_X_LPARAM(b)) / g_mal; g_dy = static_cast<float>(GET_Y_LPARAM(b)) / g_mal;
            InvalidateRect(w, nullptr, FALSE); return 0;
        case WM_MOUSELEAVE: g_mx = g_my = -1; InvalidateRect(w, nullptr, FALSE); return 0;
        case WM_LBUTTONUP: {
            // Jeden Klick genau einmal auswerten, außerhalb von WM_PAINT. Öffnen eines Links lässt Windows nebenbei weiterzeichnen
            g_mx = static_cast<float>(GET_X_LPARAM(b)) / g_mal; g_my = static_cast<float>(GET_Y_LPARAM(b)) / g_mal;
            g_klick = true; zeichnen(); g_klick = false; g_dx = g_dy = -1;
            InvalidateRect(w, nullptr, FALSE);
            if (const auto tat = std::exchange(g_danach, nullptr)) tat();
            return 0;
        }
        case WM_NCHITTEST: {  // ohne Windows-Titelleiste: am Kopf ziehen
            POINT p{GET_X_LPARAM(b), GET_Y_LPARAM(b)};
            ScreenToClient(w, &p);
            const float x = static_cast<float>(p.x) / g_mal, y = static_cast<float>(p.y) / g_mal;
            return y < kInstKopfH && !kZuOrt.drin(x, y) && !kKleinOrt.drin(x, y) ? HTCAPTION : HTCLIENT;
        }
        case WM_SETCURSOR: if (LOWORD(b) == HTCLIENT) { SetCursor(LoadCursorW(nullptr, g_hand ? IDC_HAND : IDC_ARROW)); return TRUE; } break;
        case WM_KEYDOWN: if (a == VK_ESCAPE) PostMessageW(w, WM_CLOSE, 0, 0); return 0;
        case WM_CLOSE: {  // nie mitten im Kopieren schließen
            std::lock_guard s(g_sperre);
            if (g_stand.tun == Tun::Installieren || g_stand.tun == Tun::Entfernen) return 0;
            break;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}

// Ohne Fenster, für teilen/test.sh: --check, --install oder --remove
int ohneFenster(const std::wstring& was) {
    const auto sage = [](const std::string& s) { DWORD g; WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), (s + "\n").c_str(), static_cast<DWORD>(s.size() + 1), &g, nullptr); };
    ausfuehren(Tun::Nachsehen);
    if (was == L"--install" || was == L"--remove") ausfuehren(was == L"--install" ? Tun::Installieren : Tun::Entfernen);
    const auto& l = g_stand.lage;
    sage("installed=" + (l.drauf ? l.alt : std::string("no")) + " latest=" + (l.neu.empty() ? "not reachable" : l.neu) + " minecraft=" + l.ist);
    if (!g_stand.meldung.empty()) sage(g_stand.meldung);
    return g_stand.schlecht ? 1 : 0;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE ich, HINSTANCE, PWSTR, int) {
    int n = 0;
    wchar_t** a = CommandLineToArgvW(GetCommandLineW(), &n);
    if (a && n > 1 && a[1][0] == L'-') return ohneFenster(a[1]);
    const UINT dpi = GetDpiForSystem();
    RECT platz{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &platz, 0);
    g_mal = std::max(1, static_cast<int>(std::lround(dpi / 96.0)));  // nur ganze Stufen, sonst wird die Pixelschrift unscharf
    while (g_mal > 1 && (kB * g_mal > platz.right - platz.left || kH * g_mal > platz.bottom - platz.top)) --g_mal;
    BOOL bewegt = TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &bewegt, 0);
    g_bewegung = bewegt;
    grundMalen();

    WNDCLASSEXW k{sizeof k};
    k.style = CS_DROPSHADOW;
    k.lpfnWndProc = proc; k.hInstance = ich; k.lpszClassName = L"BasaltClientInstaller";
    k.hIcon = LoadIconW(ich, MAKEINTRESOURCEW(1)); k.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassExW(&k);
    const int b = kB * g_mal, h = kH * g_mal;
    g_w = CreateWindowExW(WS_EX_APPWINDOW, k.lpszClassName, L"Basalt Client Installer", WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX, (platz.left + platz.right - b) / 2, (platz.top + platz.bottom - h) / 2, b, h, nullptr, nullptr, ich, nullptr);
    if (!g_w) return 1;
    ShowWindow(g_w, SW_SHOWNORMAL);
    starten(Tun::Nachsehen);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
