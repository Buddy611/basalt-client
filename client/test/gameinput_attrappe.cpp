// Nur zum Testen: nachgebautes GameInput mit festen Werten, gleiche Funktionstabelle wie das echte (GameInput.h).
#include <windows.h>
#include <GameInput.h>
static GameInputMouseState g_maus{};
static int g_taste = 0;
#define NEIN override { return E_NOTIMPL; }
#define NULLWERT override { return 0; }
struct Lesung final : IGameInputReading {
    STDMETHOD(QueryInterface)(REFIID, void**) NEIN
    STDMETHOD_(ULONG, AddRef)() override { return 1; }
    STDMETHOD_(ULONG, Release)() override { return 1; }
    STDMETHOD_(GameInputKind, GetInputKind)() override { return GameInputKindMouse; }
    STDMETHOD_(uint64_t, GetSequenceNumber)(GameInputKind) NULLWERT
    STDMETHOD_(uint64_t, GetTimestamp)() NULLWERT
    STDMETHOD_(void, GetDevice)(IGameInputDevice** g) override { *g = nullptr; }
    STDMETHOD_(bool, GetRawReport)(IGameInputRawDeviceReport**) NULLWERT
    STDMETHOD_(uint32_t, GetControllerAxisCount)() NULLWERT
    STDMETHOD_(uint32_t, GetControllerAxisState)(uint32_t, float*) NULLWERT
    STDMETHOD_(uint32_t, GetControllerButtonCount)() NULLWERT
    STDMETHOD_(uint32_t, GetControllerButtonState)(uint32_t, bool*) NULLWERT
    STDMETHOD_(uint32_t, GetControllerSwitchCount)() NULLWERT
    STDMETHOD_(uint32_t, GetControllerSwitchState)(uint32_t, GameInputSwitchPosition*) NULLWERT
    STDMETHOD_(uint32_t, GetKeyCount)() override { return g_taste ? 1u : 0u; }
    STDMETHOD_(uint32_t, GetKeyState)(uint32_t n, GameInputKeyState* k) override { if (!g_taste || !n) return 0; *k = {}; k->virtualKey = static_cast<uint8_t>(g_taste); return 1; }
    STDMETHOD_(bool, GetMouseState)(GameInputMouseState* s) override { *s = g_maus; return true; }
    STDMETHOD_(uint32_t, GetTouchCount)() NULLWERT
    STDMETHOD_(uint32_t, GetTouchState)(uint32_t, GameInputTouchState*) NULLWERT
    STDMETHOD_(bool, GetMotionState)(GameInputMotionState*) NULLWERT
    STDMETHOD_(bool, GetArcadeStickState)(GameInputArcadeStickState*) NULLWERT
    STDMETHOD_(bool, GetFlightStickState)(GameInputFlightStickState*) NULLWERT
    STDMETHOD_(bool, GetGamepadState)(GameInputGamepadState*) NULLWERT
    STDMETHOD_(bool, GetRacingWheelState)(GameInputRacingWheelState*) NULLWERT
    STDMETHOD_(bool, GetUiNavigationState)(GameInputUiNavigationState*) NULLWERT
} g_lesung;
// Neue Fassung: eigene Tabelle, GetKeyCount/GetKeyState/GetMouseState auf 12 bis 14, größere Mausdaten
struct MausNeu { int knoepfe, orte; long long x, y, ax, ay, rx, ry; };
static ULONG STDMETHODCALLTYPE eins(void*) { return 1; }
static void STDMETHODCALLTYPE geraet(void*, void** g) { *g = nullptr; }
static uint32_t STDMETHODCALLTYPE anzahl(void*) { return g_lesung.GetKeyCount(); }
static uint32_t STDMETHODCALLTYPE tasten(void*, uint32_t n, GameInputKeyState* k) { return g_lesung.GetKeyState(n, k); }
static bool STDMETHODCALLTYPE maus(void*, MausNeu* m) { *m = {g_maus.buttons, 3, g_maus.positionX, g_maus.positionY, g_maus.positionX + 1000, g_maus.positionY + 1000, 0, g_maus.wheelY}; return true; }
#define P(f) reinterpret_cast<void*>(&f)
static void* g_lesungNeu[15]{nullptr, P(eins), P(eins), nullptr, nullptr, P(geraet), nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, P(anzahl), P(tasten), P(maus)};
static void** g_lesungNeuObjekt = g_lesungNeu;
static HRESULT STDMETHODCALLTYPE lesungNeu(void*, int, void*, void** r) { *r = &g_lesungNeuObjekt; return S_OK; }
static void* g_tabelleNeu[5]{nullptr, P(eins), P(eins), nullptr, P(lesungNeu)};
static void** g_objektNeu = g_tabelleNeu;
static HRESULT STDMETHODCALLTYPE frage(void*, REFIID, void** o) { *o = &g_objektNeu; return S_OK; }
// Von IGameInput braucht der Test nur Release und GetCurrentReading, der Rest der Tabelle bleibt leer
static HRESULT STDMETHODCALLTYPE lesung(void*, GameInputKind, IGameInputDevice*, IGameInputReading** r) { *r = &g_lesung; return S_OK; }
static void* g_tabelle[24]{P(frage), reinterpret_cast<void*>(&eins), reinterpret_cast<void*>(&eins), nullptr, reinterpret_cast<void*>(&lesung)};
static void** g_objekt = g_tabelle;
#pragma comment(linker, "/EXPORT:GameInputCreate")
STDAPI GameInputCreate(IGameInput** g) { *g = reinterpret_cast<IGameInput*>(&g_objekt); return S_OK; }
extern "C" __declspec(dllexport) void Setze(int x, int y, int rad, int knoepfe, int taste) { g_maus = {static_cast<GameInputMouseButtons>(knoepfe), x, y, 0, rad}; g_taste = taste; }
