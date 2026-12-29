#include "eingabe.h"
#include <windowsx.h>
#include <GameInput.h>
#include <algorithm>
#include <atomic>
#include <bitset>
#include <cmath>
#include <deque>
#include <map>
#include <mutex>
#include <utility>

namespace eingabe {
namespace {

HWND g_fenster;
WNDPROC g_vorher;
std::atomic<bool> g_offen{false};
std::atomic<ULONGLONG> g_bild{0};
std::atomic<int> g_taste{VK_RSHIFT};
std::atomic<bool> g_steuert{false}, g_radUns{false};
std::atomic<float> g_tempo{1};
bool g_klickImSpiel = false;  // Maustaste in einem Menü des Spiels gedrückt, nicht in unserem
const bool g_test = GetEnvironmentVariableW(L"JAVACLIENT_TESTORDNER", nullptr, 0) != 0;
std::mutex g_sperre;
Stand g_stand;
std::deque<ULONGLONG> g_klicks[2];
RECT g_klammer{}; bool g_hatKlammer = false;
POINT g_zeiger{};
HCURSOR g_spielZeiger = nullptr;  // nur im Faden des Spielfensters benutzt
bool g_normaleMaus = false, g_normaleTasten = false, g_kandidat = false, g_strg = false, g_umsch = false;
std::bitset<256> g_verschluckt;  // bei offenem Menü gedrückte Tasten: Wiederholungen bleiben bis zum Loslassen gesperrt
ULONGLONG g_kandidatZeit = 0;
bool g_menueTasteWeg = false;  // Menütaste gedrückt, ohne dass das Spiel es weiß
int g_gefunden = 0;

decltype(&ClipCursor) g_clip = ClipCursor;
decltype(&GetCursorPos) g_pos = GetCursorPos;
decltype(&SetCursor) g_setz = SetCursor;
decltype(&GetRawInputData) g_roh = GetRawInputData;

// Toggle Keys (0 Rennen, 1 Schleichen, 2 Angreifen, 3 Benutzen): Die Mod hält die Taste für den Spieler. Minecraft sieht beim Herumlaufen nur noch, ob umgeschaltet ist,
// nicht mehr die echte Taste. In Chat, Inventar und Menüs ist sie losgelassen und die echte Taste gilt wieder.
struct Halt {
    std::atomic<int> taste{0};
    std::atomic<bool> an{false};
    int gesendet = 0;       // Taste, die das Spiel gerade als gedrückt kennt, 0 = keine. Nur im Faden des Spielfensters
    LPARAM zuletzt = 0;     // echte Angaben zur Taste (Scancode), damit unsere Meldung gleich aussieht
    GameInputKeyState gi{};  // ebenso für GameInput, unter g_giSperre
} g_halt[kHalten];

int ohneSeite(int vk) {
    return vk == VK_LSHIFT || vk == VK_RSHIFT ? VK_SHIFT : vk == VK_LCONTROL || vk == VK_RCONTROL ? VK_CONTROL : vk;
}
// Die Menütaste schaltet nie um, auch wenn sie zur selben Art gehört (rechte Umschalttaste)
Halt* haltFuer(int vk) {
    if (vk != g_taste) for (auto& h : g_halt) if (h.taste && h.taste == ohneSeite(vk)) return &h;
    return nullptr;
}
int32_t mausBit(int vk) { return vk == VK_LBUTTON ? GameInputMouseLeftButton : vk == VK_RBUTTON ? GameInputMouseRightButton : 0; }

std::atomic<bool> g_schwebt{false};
std::atomic<bool> g_unten[256];
std::bitset<256> g_beimSpiel;  // Tasten, deren Drücken das Spiel bekommen hat. Nur im Faden des Spielfensters
std::atomic<int> g_kombi{0};
std::atomic<bool> g_kombiWeg[3];  // G, B, Q: solange gedrückt, gehört die Taste uns
int kombiNr(int vk) { return vk == 'G' ? 0 : vk == 'B' ? 1 : vk == 'Q' ? 2 : -1; }
// Mouse Tweaks: Umschalt + linke Taste halten und ziehen = auf jedem Feld neu klicken, immer am echten Zeiger.
// Minecraft fragt die Taste auch direkt beim Gerät ab (GameInput). Dort bleibt sie gedrückt, deshalb zeigen wir dem Spiel auf beiden Wegen kurz „losgelassen“
constexpr WPARAM kUnser = 0x8000;   // Kennzeichen unserer Fenster-Meldungen, Windows benutzt dieses Bit nicht
constexpr ULONGLONG kZugZeit = 55;  // ms je Zustand: ein Rechenschritt von Minecraft dauert 50
std::atomic<float> g_schritt{0};    // Abstand in Bildpunkten, 0 = aus
std::atomic<bool> g_zugOben{false};  // für das Spiel gerade losgelassen
std::atomic<unsigned> g_zugGelesen{0}, g_zuege{0}, g_zugKlicks{0}, g_zugAbfragen{0};
bool g_zug = false;  // unter g_sperre: der Spieler hält die Taste wirklich
float g_zugX = 0, g_zugY = 0; ULONGLONG g_zugZeit = 0;
void klicke(bool runter) { PostMessageW(g_fenster, runter ? WM_LBUTTONDOWN : WM_LBUTTONUP, runter ? kUnser | MK_SHIFT | MK_LBUTTON : kUnser | MK_SHIFT, MAKELPARAM(static_cast<int>(g_stand.x), static_cast<int>(g_stand.y))); }
void ziehen() {  // jedes Bild
    std::lock_guard s(g_sperre);
    if (!vorn() || g_steuert || g_offen || g_schritt <= 0 || !g_umsch) g_zug = false;
    if (!g_zug) { g_zugOben = false; return; }
    const ULONGLONG jetzt = GetTickCount64(), dauer = jetzt - g_zugZeit;
    if (dauer < kZugZeit) return;
    if (g_zugOben) {
        if (g_zugGelesen < 2 && dauer < 150) return;  // das Spiel muss das Loslassen gesehen haben
        g_zugAbfragen += g_zugGelesen; ++g_zugKlicks;
        g_zugX = g_stand.x; g_zugY = g_stand.y; g_zugZeit = jetzt; g_zugOben = false; klicke(true);
    } else if (std::max(std::abs(g_stand.x - g_zugX), std::abs(g_stand.y - g_zugY)) >= g_schritt) { g_zugZeit = jetzt; g_zugGelesen = 0; g_zugOben = true; klicke(false); }
}
bool schwebt() { return g_schwebt && g_steuert && GetTickCount64() - g_bild < 1000; }
bool gesperrt() { return g_offen && GetTickCount64() - g_bild < 1000 && vorn(); }

void melde(Ereignis e) { if (g_stand.neu.size() < 256) g_stand.neu.push_back(e); }

void klick(int nr) { g_klicks[nr].push_back(GetTickCount64()); if (g_klicks[nr].size() > 200) g_klicks[nr].pop_front(); g_kandidat = false; }

void taste(int vk, bool runter, bool wiederholt) {
    if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL) g_strg = runter;
    if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT) g_umsch = runter;
    if (vk > 0 && vk < 256) g_unten[vk] = runter;
    if (runter && vk == VK_F12 && g_strg && g_umsch && !wiederholt) { melde({Art::Notaus}); g_offen = false; return; }
    // Nur kurzes Antippen zählt. So öffnet Großschreiben im Chat das Menü nicht.
    if (runter && !wiederholt) { g_kandidat = vk == g_taste; g_kandidatZeit = GetTickCount64(); }
    if (!runter && vk == g_taste && g_kandidat) { g_kandidat = false; if (GetTickCount64() - g_kandidatZeit < 500) melde({Art::Menue}); }
    if (runter && g_offen) melde({Art::Taste, 0, 0, vk});
    else if (runter && !wiederholt && steuert()) melde({Art::SpielRunter, 0, 0, vk});
    if (!runter) melde({Art::SpielHoch, 0, 0, vk});
}

int genau(WPARAM w, LPARAM l) {
    const UINT scan = (l >> 16) & 0xFF; const bool erw = l & (1 << 24);
    if (w == VK_SHIFT) return scan == 0x36 ? VK_RSHIFT : VK_LSHIFT;
    if (w == VK_CONTROL) return erw ? VK_RCONTROL : VK_LCONTROL;
    return static_cast<int>(w);
}

int mausTaste(UINT m, WPARAM a) { return m == WM_MBUTTONDOWN || m == WM_MBUTTONUP ? VK_MBUTTON : GET_XBUTTON_WPARAM(a) == XBUTTON1 ? VK_XBUTTON1 : VK_XBUTTON2; }

void rohLesen(HRAWINPUT h) {  // nur falls das Spiel die normalen Meldungen abgeschaltet hat
    RAWINPUT r{}; UINT n = sizeof r;
    if (g_roh(h, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1)) return;
    if (r.header.dwType == RIM_TYPEMOUSE && !g_normaleMaus) {
        const USHORT f = r.data.mouse.usButtonFlags;
        if (f & RI_MOUSE_LEFT_BUTTON_DOWN) klick(0);
        if (f & RI_MOUSE_RIGHT_BUTTON_DOWN) klick(1);
    } else if (r.header.dwType == RIM_TYPEKEYBOARD && !g_normaleTasten) {
        auto& k = r.data.keyboard; int vk = k.VKey;
        if (vk == VK_SHIFT) vk = k.MakeCode == 0x36 ? VK_RSHIFT : VK_LSHIFT;
        static bool unten[256];
        const bool runter = !(k.Flags & RI_KEY_BREAK);
        if (vk < 256) { taste(vk, runter, runter && unten[vk]); unten[vk] = runter; }
    }
}

LRESULT CALLBACK fensterProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    bool zu = gesperrt(), schlucken = false, radWeg = false, haltWeg = false;
    static bool warZu = false;
    if ((m == WM_LBUTTONDOWN || m == WM_LBUTTONUP) && (a & kUnser)) {
        { std::lock_guard s(g_sperre); if (m == WM_LBUTTONDOWN && !g_zug) return 0; }  // der Spieler hat inzwischen losgelassen
        a &= ~kUnser;
        return IsWindowUnicode(w) ? CallWindowProcW(g_vorher, w, m, a, b) : CallWindowProcA(g_vorher, w, m, a, b);
    }
    auto weiter = [w](UINT n, WPARAM x, LPARAM y) { return IsWindowUnicode(w) ? CallWindowProcW(g_vorher, w, n, x, y) : CallWindowProcA(g_vorher, w, n, x, y); };
    if (zu != warZu) {
        warZu = zu;
        if (zu) g_spielZeiger = GetCursor();
        else {  // Zeiger zurückgeben und dem Spiel sagen, wo die Maus jetzt ist
            g_setz(g_spielZeiger);
            POINT p;
            if (GetForegroundWindow() == w && g_pos(&p) && ScreenToClient(w, &p)) weiter(WM_MOUSEMOVE, 0, MAKELPARAM(p.x, p.y));
        }
    }
    const int knopf = m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK || m == WM_LBUTTONUP ? VK_LBUTTON : m == WM_RBUTTONDOWN || m == WM_RBUTTONDBLCLK || m == WM_RBUTTONUP ? VK_RBUTTON : 0;
    if (Halt* h = knopf ? haltFuer(knopf) : nullptr) {
        if (m == WM_LBUTTONUP || m == WM_RBUTTONUP) haltWeg = h->gesendet != 0;
        else if (!zu && steuert()) { haltWeg = true; h->an = !h->an; }
    }
    {
        std::lock_guard s(g_sperre);
        auto ort = [&] { g_stand.x = static_cast<float>(GET_X_LPARAM(b)); g_stand.y = static_cast<float>(GET_Y_LPARAM(b)); };
        auto hier = [&](Art art) { return Ereignis{art, g_stand.x, g_stand.y, 0}; };
        switch (m) {
            case WM_MOUSEMOVE: ort(); schlucken = true; break;
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: g_normaleMaus = true; ort(); klick(0); g_stand.links = true; g_klickImSpiel = !zu && !steuert(); g_zug = g_klickImSpiel && g_schritt > 0 && g_umsch; if (g_zug) ++g_zuege; g_zugOben = false; g_zugX = g_stand.x; g_zugY = g_stand.y; g_zugZeit = GetTickCount64(); if (zu) melde(hier(Art::Links)); schlucken = true; break;
            case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: g_normaleMaus = true; ort(); klick(1); if (zu) melde(hier(Art::Rechts)); schlucken = true; break;
            case WM_LBUTTONUP: g_stand.links = g_zug = false; if (zu) melde(hier(Art::LinksHoch)); else if (g_klickImSpiel) melde(hier(Art::SpielKlick)); g_klickImSpiel = false; break;  // Loslassen darf das Spiel immer wissen
            case WM_RBUTTONUP: if (!zu && !steuert()) { auto e = hier(Art::SpielKlick); e.wert = 1; melde(e); } break;  // 1 = rechts
            case WM_MBUTTONDOWN: case WM_XBUTTONDOWN: g_kandidat = false; taste(mausTaste(m, a), true, false); schlucken = true; break;
            case WM_MBUTTONUP: case WM_XBUTTONUP: taste(mausTaste(m, a), false, false); break;
            case WM_MOUSEWHEEL: radWeg = !zu && g_radUns && steuert(); if (zu || radWeg) { auto e = hier(Art::Rad); e.wert = GET_WHEEL_DELTA_WPARAM(a); melde(e); } schlucken = true; break;
            case WM_KEYDOWN: g_normaleTasten = true; taste(genau(a, b), true, (b & (1 << 30)) != 0); schlucken = a != VK_F11;
                // Beim Herumlaufen gehört die Menütaste nur uns. Für Minecraft sind beide Umschalttasten gleich, die rechte würde sonst ducken
                if (!zu && genau(a, b) == g_taste) { if (!(b & (1 << 30))) g_menueTasteWeg = steuert(); haltWeg = g_menueTasteWeg; }
                if (Halt* h = !zu && steuert() ? haltFuer(genau(a, b)) : nullptr) { haltWeg = true; h->zuletzt = b & 0x1FF0000; if (!(b & (1 << 30))) h->an = !h->an; }
                if (const int n = kombiNr(static_cast<int>(a)); n >= 0) {
                    if (!(b & (1 << 30))) g_kombiWeg[n] = !zu && steuert() && g_kombi && g_unten[g_kombi];
                    if (g_kombiWeg[n]) haltWeg = true;
                }
                if (schlucken && a < 256) { if (zu) g_verschluckt.set(a); else if (g_verschluckt[a]) { if (b & (1 << 30)) zu = true; else g_verschluckt.reset(a); } }
                break;
            case WM_KEYUP: g_normaleTasten = true; taste(genau(a, b), false, false); if (a < 256) g_verschluckt.reset(a);
                if (const int n = kombiNr(static_cast<int>(a)); n >= 0 && g_kombiWeg[n].exchange(false)) haltWeg = true;
                if (Halt* h = haltFuer(genau(a, b))) haltWeg = h->gesendet != 0;
                if (genau(a, b) == g_taste && std::exchange(g_menueTasteWeg, false)) haltWeg = true;
                break;
            case WM_CHAR: if (zu) melde({Art::Text, 0, 0, static_cast<int>(a)}); schlucken = true; break;
            case WM_INPUT: rohLesen(reinterpret_cast<HRAWINPUT>(b)); break;  // GetRawInputData unten leert sie fürs Spiel
            case WM_SETCURSOR: schlucken = LOWORD(b) == HTCLIENT; if (zu && schlucken) { g_setz(nullptr); return TRUE; } break;
            case WM_KILLFOCUS: for (auto& t : g_unten) t = false; melde({Art::SpielHoch, 0, 0, 0}); g_stand.links = g_zug = g_strg = g_umsch = g_kandidat = false; break;
        }
    }
    const bool fliegt = !zu && schwebt();
    if (m == WM_KEYDOWN && a < 256 && !zu && !fliegt && !haltWeg) g_beimSpiel.set(a);
    if (m == WM_KEYUP && a < 256) g_beimSpiel.reset(a);
    if (fliegt) {
        for (int t = 0; t < 256; ++t) if (g_beimSpiel[static_cast<size_t>(t)]) {  // was beim Einschalten noch gedrückt war, für das Spiel loslassen
            g_beimSpiel.reset(static_cast<size_t>(t));
            weiter(WM_KEYUP, static_cast<WPARAM>(t), static_cast<LPARAM>(0xC0000001u) | static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(t), MAPVK_VK_TO_VSC)) << 16);
        }
        if (schlucken && m != WM_MOUSEMOVE && m != WM_SETCURSOR && !((m == WM_KEYDOWN || m == WM_CHAR) && a == VK_ESCAPE)) haltWeg = true;
    }
    // Klicks laufen nach einem Menü nicht weiter: Rechtsklick auf eine Kiste ginge sonst nach dem Schließen sofort wieder auf
    if (zu || !steuert()) for (int i = 2; i < kHalten; ++i) g_halt[i].an = false;
    for (auto& h : g_halt) {
        const int soll = h.an && !zu && !fliegt && steuert() && vorn() ? h.taste.load() : 0;
        const int ist = h.gesendet;
        if (soll == ist) continue;
        h.gesendet = soll;  // vor dem Senden: das Spiel kann dabei selbst neue Meldungen auslösen
        if (mausBit(soll ? soll : ist)) {
            const LPARAM wo = MAKELPARAM(static_cast<int>(g_stand.x), static_cast<int>(g_stand.y));
            auto sende = [&](int t, bool runter) { weiter(t == VK_LBUTTON ? runter ? WM_LBUTTONDOWN : WM_LBUTTONUP : runter ? WM_RBUTTONDOWN : WM_RBUTTONUP, !runter ? 0 : t == VK_LBUTTON ? MK_LBUTTON : MK_RBUTTON, wo); };
            if (ist) sende(ist, false);
            if (soll) sende(soll, true);
            continue;
        }
        const LPARAM ort = h.zuletzt ? h.zuletzt : static_cast<LPARAM>(MapVirtualKeyW(static_cast<UINT>(soll ? soll : ist), MAPVK_VK_TO_VSC)) << 16;
        if (ist) weiter(WM_KEYUP, static_cast<WPARAM>(ist), static_cast<LPARAM>(0xC0000001u) | ort);
        if (soll) weiter(WM_KEYDOWN, static_cast<WPARAM>(soll), 1 | ort);
    }
    if ((zu && schlucken) || radWeg || haltWeg) return 0;
    return weiter(m, a, b);
}

BOOL WINAPI meinClip(const RECT* r) {
    // Minecraft hält den Zeiger beim Spielen auf einem einzigen Punkt fest, in Chat, Inventar und Menüs nicht
    const bool steuertJetzt = r && r->right - r->left <= 2 && r->bottom - r->top <= 2;
    if (g_steuert.exchange(steuertJetzt) != steuertJetzt && g_fenster) PostMessageW(g_fenster, WM_NULL, 0, 0);  // gehaltene Tasten gleich nachziehen
    if (!gesperrt()) return g_test ? TRUE : g_clip(r);
    std::lock_guard s(g_sperre);
    g_hatKlammer = r != nullptr; if (r) g_klammer = *r;
    return TRUE;
}
BOOL WINAPI meinePos(LPPOINT p) { if (gesperrt() && p) { *p = g_zeiger; return TRUE; } return g_pos(p); }
HCURSOR WINAPI meinSetz(HCURSOR c) { return gesperrt() ? std::exchange(g_spielZeiger, c) : g_setz(c); }
UINT WINAPI meinRoh(HRAWINPUT h, UINT was, LPVOID d, PUINT n, UINT kopf) {
    const UINT r = g_roh(h, was, d, n, kopf);
    if (was == RID_INPUT && d && r != static_cast<UINT>(-1) && r >= sizeof(RAWINPUTHEADER) && (gesperrt() || schwebt())) {
        auto* e = static_cast<RAWINPUT*>(d);
        if (e->header.dwType == RIM_TYPEMOUSE) {
            auto& m = e->data.mouse; m.usButtonData = 0;
            if (gesperrt()) { m.lLastX = m.lLastY = 0; m.usFlags = MOUSE_MOVE_RELATIVE; }
            m.usButtonFlags &= RI_MOUSE_LEFT_BUTTON_UP | RI_MOUSE_RIGHT_BUTTON_UP | RI_MOUSE_MIDDLE_BUTTON_UP | RI_MOUSE_BUTTON_4_UP | RI_MOUSE_BUTTON_5_UP;
        } else if (e->header.dwType == RIM_TYPEKEYBOARD && !(e->data.keyboard.Flags & RI_KEY_BREAK) && (gesperrt() || e->data.keyboard.VKey != VK_ESCAPE)) {
            e->data.keyboard.VKey = 0xFF; e->data.keyboard.MakeCode = 0; e->data.keyboard.Message = 0;
        }
    }
    return r;
}

// ---------- GameInput: Minecraft liest die Maus auch hierüber ----------
// Bei offenem Menü: nichts gedrückt, Maus und Rad stehen still. Was beim Schließen noch gedrückt ist,
// zählt erst nach dem Loslassen wieder, und die Kamera springt nicht.
// Es gibt zwei Fassungen mit eigener Funktionstabelle. Minecraft 1.26.71 holt erst die alte und tauscht sie gegen die neue.
constexpr GUID kGiNeu{0xbbaa66d2, 0x837a, 0x40f7, {0xa3, 0x03, 0x91, 0x7d, 0x50, 0x09, 0x55, 0xf4}};
struct MausAlt { int32_t knoepfe; int64_t weg[4]; };                         // x, y, Rad x, Rad y
struct MausNeu { int32_t knoepfe, orte; int64_t weg[2], ort[2], rad[2]; };   // am echten GameInput nachgemessen
static_assert(sizeof(MausAlt) == sizeof(GameInputMouseState) && sizeof(MausNeu) == 56);

// Summe einer Mausachse, wie das Spiel sie sehen soll: angehalten im Menü, langsamer beim Zoomen
struct Weg {
    bool da = false;
    int64_t roh = 0, aus = 0;
    double rest = 0;
    void lies(int64_t& wert, bool zu, float tempo = 1) {
        if (!da) { da = true; roh = aus = wert; return; }
        const double d = static_cast<double>(wert - roh) * tempo + rest;
        if (!zu) { const auto ganz = static_cast<int64_t>(d); aus += ganz; rest = d - static_cast<double>(ganz); }
        roh = wert; wert = aus;
    }
};
struct MausStand { Weg weg[4]; int64_t ort[2]{}; int32_t knoepfe = 0; };  // je angeschlossener Maus
std::map<std::pair<int, void*>, MausStand> g_maeuse;
std::mutex g_giSperre;
std::bitset<256> g_giGehalten;

template <class T> T methode(void* objekt, int nr) { return reinterpret_cast<T>((*static_cast<void***>(objekt))[nr]); }
using MausFn = bool(STDMETHODCALLTYPE*)(void*, void*);
using AnzahlFn = uint32_t(STDMETHODCALLTYPE*)(void*);
using TastenFn = uint32_t(STDMETHODCALLTYPE*)(void*, uint32_t, GameInputKeyState*);
MausFn g_giMaus[2];
AnzahlFn g_giAnzahl[2];
TastenFn g_giTasten[2];
constexpr int kAnzahlNr[2]{14, 12};  // danach folgen GetKeyState und GetMouseState, GetDevice steht auf 6 und 5

void* geraet(void* lesung, int neu) {
    IUnknown* g = nullptr;
    methode<void(STDMETHODCALLTYPE*)(void*, IUnknown**)>(lesung, neu ? 5 : 6)(lesung, &g);
    if (g) g->Release();  // nur als Unterscheidung benutzt, nie angefasst
    return g;
}
void knoepfe(MausStand& m, int32_t& k, bool zu) {
    m.knoepfe = zu ? m.knoepfe | k : m.knoepfe & k;
    k = zu ? 0 : k & ~m.knoepfe;
    if (!zu && steuert() && vorn()) for (auto& h : g_halt) if (const int32_t bit = mausBit(h.taste)) k = h.an ? k | bit : k & ~bit;
}
bool STDMETHODCALLTYPE meinGiMausAlt(void* r, void* ziel) {
    if (!g_giMaus[0](r, ziel)) return false;
    const bool zu = gesperrt();
    void* g = geraet(r, 0);
    std::lock_guard l(g_giSperre);
    auto& m = g_maeuse[{0, g}]; auto& s = *static_cast<MausAlt*>(ziel);
    const bool zoomt = g_radUns && steuert();
    for (int i = 0; i < 4; ++i) m.weg[i].lies(s.weg[i], zu || (i > 1 && (zoomt || schwebt())), i < 2 && zoomt ? g_tempo.load() : 1);
    knoepfe(m, s.knoepfe, zu || schwebt());
    if (g_zugOben) { s.knoepfe &= ~GameInputMouseLeftButton; ++g_zugGelesen; }
    return true;
}
bool STDMETHODCALLTYPE meinGiMausNeu(void* r, void* ziel) {
    if (!g_giMaus[1](r, ziel)) return false;
    const bool zu = gesperrt();
    void* g = geraet(r, 1);
    std::lock_guard l(g_giSperre);
    auto& m = g_maeuse[{1, g}]; auto& s = *static_cast<MausNeu*>(ziel);
    const bool zoomt = g_radUns && steuert();
    for (int i = 0; i < 2; ++i) {
        m.weg[i].lies(s.weg[i], zu, zoomt ? g_tempo.load() : 1); m.weg[i + 2].lies(s.rad[i], zu || zoomt || schwebt());
        if (zu) s.ort[i] = m.ort[i]; else m.ort[i] = s.ort[i];  // Platz auf dem Bildschirm: danach wieder der echte
    }
    knoepfe(m, s.knoepfe, zu || schwebt());
    if (g_zugOben) { s.knoepfe &= ~GameInputMouseLeftButton; ++g_zugGelesen; }
    return true;
}
uint32_t giTasten(int neu, void* r, GameInputKeyState (&aus)[64]) {
    GameInputKeyState alle[64];
    const uint32_t n = std::min(g_giTasten[neu](r, 64, alle), 64u);
    const bool fliegt = !gesperrt() && schwebt(), zu = gesperrt() || fliegt;
    std::lock_guard l(g_giSperre);
    std::bitset<256> jetzt;
    for (uint32_t i = 0; i < n; ++i) jetzt.set(alle[i].virtualKey);
    g_giGehalten = zu ? g_giGehalten | jetzt : g_giGehalten & jetzt;
    uint32_t m = 0;
    if (fliegt) { g_giGehalten.reset(VK_ESCAPE); for (uint32_t i = 0; i < n; ++i) if (alle[i].virtualKey == VK_ESCAPE) aus[m++] = alle[i]; }
    for (uint32_t i = 0; i < n && !zu; ++i) {
        const bool rechts = alle[i].virtualKey == VK_SHIFT && alle[i].scanCode == 0x36;
        if (steuert() && (rechts ? VK_RSHIFT : alle[i].virtualKey) == g_taste) continue;
        if (const int k = kombiNr(alle[i].virtualKey); k >= 0 && (g_kombiWeg[k] || (steuert() && g_kombi && g_unten[g_kombi]))) continue;
        Halt* h = steuert() ? haltFuer(alle[i].virtualKey) : nullptr;
        if (h) h->gi = alle[i];
        else if (!g_giGehalten[alle[i].virtualKey]) aus[m++] = alle[i];
    }
    if (!zu && steuert() && vorn()) for (auto& h : g_halt) if (const int t = h.taste; t && !mausBit(t) && h.an && m < 64) {
        GameInputKeyState k = h.gi;
        if (ohneSeite(k.virtualKey) != t) {
            k = {};
            k.virtualKey = static_cast<uint8_t>(t == VK_SHIFT ? VK_LSHIFT : t == VK_CONTROL ? VK_LCONTROL : t);
            k.scanCode = MapVirtualKeyW(static_cast<UINT>(t), MAPVK_VK_TO_VSC);
        }
        aus[m++] = k;
    }
    return m;
}
template <int neu> uint32_t STDMETHODCALLTYPE meinGiAnzahl(void* r) { GameInputKeyState k[64]; return giTasten(neu, r, k); }
template <int neu> uint32_t STDMETHODCALLTYPE meinGiTasten(void* r, uint32_t platz, GameInputKeyState* ziel) {
    GameInputKeyState k[64];
    const uint32_t n = std::min(giTasten(neu, r, k), platz);
    std::copy_n(k, n, ziel);
    return n;
}

template <class T> bool eintrag(void** tabelle, int nr, T neu, T& alt) {
    DWORD schutz;
    if (!VirtualProtect(&tabelle[nr], sizeof(void*), PAGE_READWRITE, &schutz)) return false;
    alt = reinterpret_cast<T>(tabelle[nr]);
    InterlockedExchangePointer(&tabelle[nr], reinterpret_cast<void*>(neu));
    VirtualProtect(&tabelle[nr], sizeof(void*), schutz, &schutz);
    return true;
}

// Tauscht eine Windows-Funktion nur in der Importtabelle des Spiels aus, sonst nirgends.
bool umlenken(const char* name, void* neu) {
    auto* basis = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(basis + reinterpret_cast<IMAGE_DOS_HEADER*>(basis)->e_lfanew);
    const auto& v = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!v.VirtualAddress) return false;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(basis + v.VirtualAddress); d->Name; ++d) {
        if (_stricmp(reinterpret_cast<char*>(basis + d->Name), "user32.dll") != 0 || !d->OriginalFirstThunk) continue;
        auto* n = reinterpret_cast<IMAGE_THUNK_DATA*>(basis + d->OriginalFirstThunk);
        auto* z = reinterpret_cast<IMAGE_THUNK_DATA*>(basis + d->FirstThunk);
        for (; n->u1.AddressOfData; ++n, ++z) {
            if (IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal)) continue;
            if (std::strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(basis + n->u1.AddressOfData)->Name, name) != 0) continue;
            DWORD alt;
            if (!VirtualProtect(&z->u1.Function, sizeof(void*), PAGE_READWRITE, &alt)) return false;
            InterlockedExchangePointer(reinterpret_cast<void**>(&z->u1.Function), neu);
            VirtualProtect(&z->u1.Function, sizeof(void*), alt, &alt);
            return true;
        }
    }
    return false;
}

}  // namespace

void verbinden(HWND f) {
    if (g_fenster == f) return;
    if (!g_fenster) {
        g_gefunden = (umlenken("ClipCursor", meinClip) ? 1 : 0) + (umlenken("GetCursorPos", meinePos) ? 2 : 0) + (umlenken("SetCursor", meinSetz) ? 4 : 0) + (umlenken("GetRawInputData", meinRoh) ? 8 : 0);
    }
    g_fenster = f;
    const auto neu = reinterpret_cast<LONG_PTR>(fensterProc);
    g_vorher = reinterpret_cast<WNDPROC>(IsWindowUnicode(f) ? GetWindowLongPtrW(f, GWLP_WNDPROC) : GetWindowLongPtrA(f, GWLP_WNDPROC));
    if (IsWindowUnicode(f)) SetWindowLongPtrW(f, GWLP_WNDPROC, neu); else SetWindowLongPtrA(f, GWLP_WNDPROC, neu);
}
bool gameInputSperren(std::string& meldung) {
    HMODULE h = GetModuleHandleW(L"GameInputRedist.dll");
    if (!h) h = GetModuleHandleW(L"GameInput.dll");
    auto f = h ? reinterpret_cast<HRESULT(WINAPI*)(IUnknown**)>(GetProcAddress(h, "GameInputCreate")) : nullptr;
    if (!f) return false;
    IUnknown* g[2]{};
    if (FAILED(f(&g[0])) || !g[0]) return false;
    g[0]->QueryInterface(kGiNeu, reinterpret_cast<void**>(&g[1]));
    // Alle Abfragen einer Fassung benutzen dieselbe Funktionstabelle, eine beliebige genügt
    IUnknown* r[2]{};
    bool da = true;
    for (int i = 0; i < 2; ++i)
        if (g[i] && (FAILED(methode<HRESULT(STDMETHODCALLTYPE*)(void*, int, void*, IUnknown**)>(g[i], 4)(g[i], GameInputKindMouse, nullptr, &r[i])) || !r[i])) da = false;
    if (da) {
        bool ok[2]{};
        for (int i = 0; i < 2; ++i) if (r[i]) {
            auto** t = *reinterpret_cast<void***>(r[i]); const int nr = kAnzahlNr[i];
            ok[i] = eintrag<TastenFn>(t, nr + 1, i ? meinGiTasten<1> : meinGiTasten<0>, g_giTasten[i]) && eintrag<AnzahlFn>(t, nr, i ? meinGiAnzahl<1> : meinGiAnzahl<0>, g_giAnzahl[i]) &&
                    eintrag<MausFn>(t, nr + 2, i ? meinGiMausNeu : meinGiMausAlt, g_giMaus[i]);
        }
        meldung = std::string("Eingabe: GameInput bei offenem Menü gesperrt: alte Fassung ") + (ok[0] ? "ja" : "NEIN") + ", neue Fassung " + (ok[1] ? "ja" : "NEIN");
    }
    for (int i = 0; i < 2; ++i) { if (r[i]) r[i]->Release(); if (g[i]) g[i]->Release(); }
    return da;
}
std::string diagnose() {
    std::string s = "Eingabe: umgelenkt " + std::to_string(g_gefunden) + "/15, GameInput " + (GetModuleHandleW(L"GameInput.dll") || GetModuleHandleW(L"GameInputRedist.dll") ? "geladen" : "nicht geladen");
    RAWINPUTDEVICE d[16]; UINT n = 16;
    const UINT r = GetRegisteredRawInputDevices(d, &n, sizeof *d);
    if (r != static_cast<UINT>(-1)) for (UINT i = 0; i < r; ++i) { char b[64]; std::snprintf(b, sizeof b, ", roh %u/%u Merker 0x%lX", d[i].usUsagePage, d[i].usUsage, d[i].dwFlags); s += b; }
    return s;
}
std::string ziehDiagnose() { return "Mouse Tweaks: " + std::to_string(g_zuege) + "-mal gezogen, " + std::to_string(g_zugKlicks) + " Klicks, " + std::to_string(g_zugAbfragen) + "-mal dabei am Gerät abgefragt"; }
Stand abholen() { std::lock_guard s(g_sperre); Stand r = g_stand; g_stand.neu.clear(); return r; }
void offen(bool an) {
    if (g_offen == an) return;
    if (an) {
        { std::lock_guard s(g_sperre); g_hatKlammer = false; if (GetClipCursor(&g_klammer)) {
              RECT alles{GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), 0, 0};
              alles.right = alles.left + GetSystemMetrics(SM_CXVIRTUALSCREEN); alles.bottom = alles.top + GetSystemMetrics(SM_CYVIRTUALSCREEN);
              g_hatKlammer = !EqualRect(&alles, &g_klammer); }
          g_pos(&g_zeiger); POINT p = g_zeiger; ScreenToClient(g_fenster, &p); g_stand.x = static_cast<float>(p.x); g_stand.y = static_cast<float>(p.y); }
        g_bild = GetTickCount64(); g_offen = true; PostMessageW(g_fenster, WM_NULL, 0, 0); if (GetForegroundWindow() == g_fenster) g_clip(nullptr);
    } else {
        g_offen = false; PostMessageW(g_fenster, WM_NULL, 0, 0);  // damit fensterProc den Wechsel sofort merkt
        std::lock_guard s(g_sperre);
        if (GetForegroundWindow() == g_fenster) g_clip(g_hatKlammer ? &g_klammer : nullptr);
    }
}
void menueTaste(int vk) { g_taste = vk; }
bool imSpielmenue() { return (g_gefunden & 1) && !g_steuert; }
bool steuert() { return g_steuert && !g_offen; }
void radFuerUns(bool an, float tempo) { g_tempo = tempo; g_radUns = an; }
void lebenszeichen() { g_bild = GetTickCount64(); ziehen(); }
void zeigerAuf(int x, int y) {
    if (!g_fenster || !vorn()) return;
    if (g_test) { PostMessageW(g_fenster, WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); return; }
    POINT p{x, y};
    ClientToScreen(g_fenster, &p);
    const double b = GetSystemMetrics(SM_CXVIRTUALSCREEN), h = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    INPUT i{}; i.type = INPUT_MOUSE;
    i.mi.dx = static_cast<LONG>((p.x - GetSystemMetrics(SM_XVIRTUALSCREEN) + .5) * 65536 / b); i.mi.dy = static_cast<LONG>((p.y - GetSystemMetrics(SM_YVIRTUALSCREEN) + .5) * 65536 / h);
    i.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
    SendInput(1, &i, sizeof i);
}
void druecken(bool runter) {
    if (!g_fenster || (runter && !vorn())) return;
    if (g_test) { std::lock_guard s(g_sperre); PostMessageW(g_fenster, runter ? WM_LBUTTONDOWN : WM_LBUTTONUP, runter ? MK_LBUTTON : 0, MAKELPARAM(static_cast<int>(g_stand.x), static_cast<int>(g_stand.y))); return; }
    INPUT i{}; i.type = INPUT_MOUSE; i.mi.dwFlags = runter ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    SendInput(1, &i, sizeof i);
}
void escape() {
    if (!g_fenster || !vorn()) return;
    if (g_test) { PostMessageW(g_fenster, WM_KEYDOWN, VK_ESCAPE, 0x10001); PostMessageW(g_fenster, WM_KEYUP, VK_ESCAPE, static_cast<LPARAM>(0xC0010001u)); return; }
    INPUT i[2]{}; for (auto& q : i) { q.type = INPUT_KEYBOARD; q.ki.wVk = VK_ESCAPE; q.ki.wScan = 1; }
    i[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, i, sizeof *i);
}
void ziehKlicks(float schritt) { g_schritt = schritt; }
void schliessen() { if (g_fenster) PostMessageW(g_fenster, WM_CLOSE, 0, 0); }
void halten(int nr, int taste) {
    Halt& h = g_halt[nr];
    if (h.taste == taste) return;
    h.an = false;
    h.taste = taste;
    if (g_fenster) PostMessageW(g_fenster, WM_NULL, 0, 0);
}
void kombiTaste(int vk) { g_kombi = vk > 0 && vk < 256 ? vk : 0; }
void schweben(bool an) { if (g_schwebt.exchange(an) != an && g_fenster) PostMessageW(g_fenster, WM_NULL, 0, 0); }
bool unten(int vk) { return vk > 0 && vk < 256 && g_unten[vk]; }
bool gehalten(int nr) { return g_halt[nr].an; }
bool vorn() { const HWND v = GetForegroundWindow(); return v && (v == g_fenster || g_test); }
int klicks(int nr) {
    std::lock_guard s(g_sperre);
    auto& k = g_klicks[nr]; const auto jetzt = GetTickCount64();
    while (!k.empty() && jetzt - k.front() > 1000) k.pop_front();
    return static_cast<int>(k.size());
}

}  // namespace eingabe
