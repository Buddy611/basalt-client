#include "overlay.h"
#include <atomic>
#include <deque>
#include <memory>
#include <stdexcept>
#include "eingabe.h"
#include "teile.h"

using Microsoft::WRL::ComPtr;

namespace overlay {
namespace {

std::function<bool(Leinwand&)> g_zeichne;
std::function<void(const std::string&)> g_ausfall;
std::atomic<bool> g_aktiv{false};
std::atomic<unsigned long long> g_bilder{0};
std::atomic<float> g_fps{0};
std::unique_ptr<Zeichner> g_zeichner;
IDXGISwapChain* g_kette;
Leinwand g_leinwand;
size_t g_schlangeOrt;  // wo in der Bildkette die Befehlsschlange steht, wird an einer eigenen Kette gemessen
void* g_schlangeTabelle;

using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using Present1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain1*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
using ResizeFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
using Resize1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT, const UINT*, IUnknown* const*);
PresentFn g_present; Present1Fn g_present1; ResizeFn g_resize; Resize1Fn g_resize1;

void bildzaehler() {
    static std::deque<double> zeiten;
    static const double takt = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return static_cast<double>(f.QuadPart); }();
    LARGE_INTEGER j; QueryPerformanceCounter(&j);
    const double t = j.QuadPart / takt;
    zeiten.push_back(t);
    while (zeiten.size() > 2 && t - zeiten.front() > 1) zeiten.pop_front();
    if (zeiten.size() > 1 && t > zeiten.front()) g_fps = static_cast<float>((zeiten.size() - 1) / (t - zeiten.front()));
}

BOOL CALLBACK hauptfenster(HWND w, LPARAM ziel) {
    DWORD p = 0; GetWindowThreadProcessId(w, &p);
    if (p != GetCurrentProcessId() || !IsWindowVisible(w) || GetWindow(w, GW_OWNER)) return TRUE;
    *reinterpret_cast<HWND*>(ziel) = w; return FALSE;
}

void bild(IDXGISwapChain* k) {
    ComPtr<IDXGISwapChain3> kette;
    if (FAILED(k->QueryInterface(IID_PPV_ARGS(&kette)))) return;
    DXGI_SWAP_CHAIN_DESC1 d; HWND f = nullptr;
    if (FAILED(kette->GetDesc1(&d)) || d.Width < 300 || d.Height < 200) return;
    if (FAILED(kette->GetHwnd(&f)) || !f) EnumWindows(hauptfenster, reinterpret_cast<LPARAM>(&f));
    if (!f) return;
    if (k != g_kette) {
        auto* s = *reinterpret_cast<ID3D12CommandQueue**>(reinterpret_cast<BYTE*>(k) + g_schlangeOrt);
        if (!s || *reinterpret_cast<void**>(s) != g_schlangeTabelle) throw std::runtime_error("Game command queue not found");
        if (g_zeichner) g_zeichner->warten();
        g_zeichner = std::make_unique<Zeichner>();
        g_zeichner->einrichten(kette.Get(), s);
        g_kette = k;
        eingabe::verbinden(GetAncestor(f, GA_ROOT));
    }
    bildzaehler();
    g_leinwand.beginnen(static_cast<float>(d.Width), static_cast<float>(d.Height));
    const bool unscharf = g_zeichne(g_leinwand);
    g_zeichner->zeichnen(kette.Get(), g_leinwand, unscharf);
    eingabe::lebenszeichen();
    ++g_bilder;
}

void versuche(const std::function<void()>& was) {
    std::string grund;
    if (teile::geschuetzt(was, grund)) return;
    if (g_aktiv.exchange(false)) { eingabe::offen(false); teile::geschuetzt([&] { g_ausfall(grund); }, grund); }
}

thread_local bool t_drin = false;
void vorPresent(IDXGISwapChain* k, UINT merker) {
    if (!g_aktiv || t_drin || (merker & DXGI_PRESENT_TEST)) return;
    t_drin = true; versuche([&] { bild(k); }); t_drin = false;
}
void vorResize(IDXGISwapChain* k) { if (g_aktiv && k == g_kette && g_zeichner) versuche([] { g_zeichner->groesseNeu(); }); }

// s = auf wie viele Bildwechsel des Bildschirms gewartet wird, 0 = gar nicht (VSync aus)
std::atomic<bool> g_ohneVsync{false};
std::atomic<int> g_gewuenscht{-1};  // was Minecraft zuletzt wollte, fürs Log
UINT warten(IDXGISwapChain* k, UINT s) {
    if (k != g_kette || !g_aktiv) return s;
    g_gewuenscht = static_cast<int>(s);
    return g_ohneVsync ? 0 : s;
}
HRESULT STDMETHODCALLTYPE meinPresent(IDXGISwapChain* k, UINT s, UINT f) { vorPresent(k, f); return g_present(k, warten(k, s), f); }
HRESULT STDMETHODCALLTYPE meinPresent1(IDXGISwapChain1* k, UINT s, UINT f, const DXGI_PRESENT_PARAMETERS* p) { vorPresent(k, f); return g_present1(k, warten(k, s), f, p); }
HRESULT STDMETHODCALLTYPE meinResize(IDXGISwapChain* k, UINT n, UINT b, UINT h, DXGI_FORMAT f, UINT m) { vorResize(k); return g_resize(k, n, b, h, f, m); }
HRESULT STDMETHODCALLTYPE meinResize1(IDXGISwapChain3* k, UINT n, UINT b, UINT h, DXGI_FORMAT f, UINT m, const UINT* x, IUnknown* const* q) { vorResize(k); return g_resize1(k, n, b, h, f, m, x, q); }

template <class T> void tausche(void** tabelle, int nr, T neu, T& alt) {
    DWORD schutz;
    if (!VirtualProtect(&tabelle[nr], sizeof(void*), PAGE_READWRITE, &schutz)) throw std::runtime_error("Display output is protected");
    alt = reinterpret_cast<T>(tabelle[nr]);
    InterlockedExchangePointer(&tabelle[nr], reinterpret_cast<void*>(neu));
    VirtualProtect(&tabelle[nr], sizeof(void*), schutz, &schutz);
}
void pruefe(HRESULT h, const char* was) { if (FAILED(h)) throw std::runtime_error(was); }

}  // namespace

void starten(std::function<bool(Leinwand&)> zeichne, std::function<void(const std::string&)> ausfall) {
    g_zeichne = std::move(zeichne); g_ausfall = std::move(ausfall);
    for (int i = 0; i < 300 && !(GetModuleHandleW(L"d3d12.dll") && GetModuleHandleW(L"dxgi.dll")); ++i) Sleep(100);
    HMODULE d12 = GetModuleHandleW(L"d3d12.dll"), dx = GetModuleHandleW(L"dxgi.dll");
    if (!d12 || !dx) throw std::runtime_error("Game does not use DirectX 12");
    auto geraetFn = reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d12, "D3D12CreateDevice"));
    auto fabrikFn = reinterpret_cast<HRESULT(WINAPI*)(REFIID, void**)>(GetProcAddress(dx, "CreateDXGIFactory1"));
    if (!geraetFn || !fabrikFn) throw std::runtime_error("DirectX functions missing");

    // Eigene kleine Bildkette anlegen: Alle Ketten teilen sich dieselbe Funktionstabelle
    HWND w = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, nullptr, nullptr, nullptr, nullptr);
    struct Zu { HWND w; ~Zu() { DestroyWindow(w); } } zu{w};
    ComPtr<ID3D12Device> g; ComPtr<ID3D12CommandQueue> s; ComPtr<IDXGIFactory2> f; ComPtr<IDXGISwapChain1> k1; ComPtr<IDXGISwapChain3> k;
    pruefe(geraetFn(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&g)), "DirectX 12 device");
    D3D12_COMMAND_QUEUE_DESC q{D3D12_COMMAND_LIST_TYPE_DIRECT};
    pruefe(g->CreateCommandQueue(&q, IID_PPV_ARGS(&s)), "Command queue");
    pruefe(fabrikFn(IID_PPV_ARGS(&f)), "DXGI");
    DXGI_SWAP_CHAIN_DESC1 d{}; d.Width = d.Height = 64; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM; d.SampleDesc.Count = 1;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.BufferCount = 2; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    pruefe(f->CreateSwapChainForHwnd(s.Get(), w, &d, nullptr, nullptr, &k1), "Swap chain");
    pruefe(k1.As(&k), "Swap chain");
    auto* roh = reinterpret_cast<BYTE*>(static_cast<IDXGISwapChain*>(k1.Get()));
    g_schlangeOrt = 0;
    for (size_t i = sizeof(void*); i < 0x400 && !g_schlangeOrt; i += sizeof(void*))
        if (*reinterpret_cast<void**>(roh + i) == s.Get()) g_schlangeOrt = i;
    if (!g_schlangeOrt) throw std::runtime_error("Unknown swap chain layout");
    g_schlangeTabelle = *reinterpret_cast<void**>(s.Get());

    auto** t = *reinterpret_cast<void***>(roh);
    g_aktiv = true;
    tausche<PresentFn>(t, 8, meinPresent, g_present);
    tausche<ResizeFn>(t, 13, meinResize, g_resize);
    tausche<Present1Fn>(t, 22, meinPresent1, g_present1);
    tausche<Resize1Fn>(t, 39, meinResize1, g_resize1);

    for (int i = 0; i < 600 && g_bilder < 30; ++i) {  // erst "an", wenn wirklich gezeichnet wird
        if (!g_aktiv) throw std::runtime_error("Drawing failed");
        Sleep(100);
    }
    if (g_bilder < 30) { g_aktiv = false; throw std::runtime_error("Game display output not found"); }
}
unsigned long long bilder() { return g_bilder; }
float fps() { return g_fps; }
void ohneVsync(bool an) { g_ohneVsync = an; }
std::string diagnose() { return "Bildausgabe: Minecraft will auf " + std::to_string(g_gewuenscht.load()) + " Bildwechsel warten, VSync " + (g_ohneVsync ? "ausgeschaltet" : "wie eingestellt"); }
void knopfFragen(int x, int y) { if (g_zeichner) g_zeichner->fragen(x, y); }
int knopfGefunden() { return g_zeichner ? g_zeichner->knopfGefunden() : 0; }

}  // namespace overlay
