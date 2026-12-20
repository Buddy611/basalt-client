#include "itemtext.h"
#include <algorithm>
#include <atomic>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include "signaturen.h"
#include "spiel.h"
#include "suche.h"
#include "welt.h"

namespace itemtext {
namespace {
using namespace suche;

using TextFn = void(__fastcall*)(void*, const void*, void*, void*, bool);  // Item, Stapel, Level, Text, mehr
std::vector<void**> g_tabellen;                       // Anfang der Funktionstabelle je Item-Art
std::string g_grund = "not searched yet";
std::unordered_map<const void*, TextFn> g_original;   // nach dem Einhängen nur noch gelesen
void* g_anhang = nullptr;
std::atomic<ULONGLONG> g_bis{0};
std::atomic<int> g_fehler{0};
std::atomic<unsigned> g_zeilen{0};
constexpr int kAufgeben = 3;

// nocf: steht nicht in der Sprungliste des Spiels, ohne das beendet Windows das Spiel sofort
__declspec(guard(nocf)) __declspec(noinline) void anhaengen(void* text, const std::string* zeile) { reinterpret_cast<void(__fastcall*)(void*, const std::string*)>(g_anhang)(text, zeile); }
bool anhaengenSicher(void* text, const std::string* zeile) {
    __try { anhaengen(text, zeile); return true; }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return false; }
}
void __fastcall meinText(void* item, const void* stapel, void* level, void* text, bool mehr) {
    const auto o = g_original.find(*static_cast<const void* const*>(item));
    if (o == g_original.end()) return;  // kann nicht sein: nur aus diesen Tabellen wird hierher gesprungen
    o->second(item, stapel, level, text, mehr);
    if (GetTickCount64() > g_bis || g_fehler >= kAufgeben || !stapel || !text) return;
    int schaden = 0, hoechstens = 0;
    if (!welt::haltbarkeit(stapel, schaden, hoechstens)) { ++g_fehler; return; }
    if (hoechstens <= 0 || schaden <= 0 || schaden > hoechstens) return;
    const std::string zeile = "\n\xC2\xA7" "7Durability: " + std::to_string(hoechstens - schaden) + " / " + std::to_string(hoechstens) + "\xC2\xA7r";
    if (anhaengenSicher(text, &zeile)) ++g_zeilen; else ++g_fehler;
}
}  // namespace

const std::string& suchen(const unsigned char* basis) {
    g_tabellen.clear();
    const auto t = imCode(basis, signaturen::kItemText, 2);
    if (t.size() != 1) return g_grund = "not found in this Minecraft version";
    const Byte* grund = anfang(basis, t[0]);
    g_anhang = (sprung(t[0] + muster(signaturen::kItemText).size()));
    g_grund = "looks different in this Minecraft version";
    std::vector<Bereich> code, daten;
    const auto* nt = kopf(basis);
    const auto* s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++s) {
        const Bereich b{basis + s->VirtualAddress, basis + s->VirtualAddress + s->Misc.VirtualSize};
        if (s->Characteristics & IMAGE_SCN_MEM_EXECUTE) code.push_back(b);
        else if ((s->Characteristics & IMAGE_SCN_CNT_INITIALIZED_DATA) && !(s->Characteristics & IMAGE_SCN_MEM_WRITE)) daten.push_back(b);
    }
    auto imProgramm = [&](const void* p) { return std::any_of(code.begin(), code.end(), [&](const Bereich& b) { return p >= b.von && p < b.bis; }); };
    if (!grund || !imProgramm(g_anhang)) return g_grund;
    auto alle = [&](auto&& f) { for (auto& b : daten) for (auto* p = reinterpret_cast<void* const*>(b.von); reinterpret_cast<const Byte*>(p + 1) <= b.bis; ++p) f(const_cast<void**>(p), b); };
    constexpr int kPlatz = signaturen::kItemTextPlatz, kHinter = 40;
    std::vector<void**> sicher;
    alle([&](void** p, const Bereich& b) { if (*p == grund && reinterpret_cast<const Byte*>(p - kPlatz) >= b.von && reinterpret_cast<const Byte*>(p + kHinter + 1) <= b.bis) sicher.push_back(p - kPlatz); });
    if (sicher.empty()) return g_grund;
    // Rüstung, Schild und andere haben eine eigene Textfunktion. Ihre Tabellen verraten sich durch die übrigen Funktionen, die alle Items gemeinsam haben
    std::unordered_map<const void*, int> gemeinsam;
    for (int d = 0; d < kPlatz + kHinter; ++d) {
        std::unordered_map<const void*, size_t> wie;
        for (void** q : sicher) ++wie[q[d]];
        const auto m = std::max_element(wie.begin(), wie.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
        if (m->second * 10 >= sicher.size() * 8 && imProgramm(m->first)) gemeinsam.try_emplace(m->first, d);
    }
    std::unordered_map<const void*, std::vector<void**>> orte;
    alle([&](void** p, const Bereich& b) {
        const auto f = gemeinsam.find(*p);
        if (f == gemeinsam.end() || reinterpret_cast<const Byte*>(p - f->second) < b.von || reinterpret_cast<const Byte*>(p - f->second + kPlatz + kHinter) > b.bis) return;
        if (auto& o = orte[*p]; o.size() <= 250) o.push_back(p - f->second);
    });
    std::unordered_map<void**, int> stimmen;
    for (auto& [f, o] : orte) if (o.size() <= 250) for (void** q : o) ++stimmen[q];  // was überall vorkommt, sagt nichts
    for (auto& [q, n] : stimmen) if (n >= 10 && std::find(sicher.begin(), sicher.end(), q) == sicher.end()) sicher.push_back(q);
    if (sicher.size() > 400) return g_grund;
    for (void** q : sicher) if (!imProgramm(q[kPlatz])) return g_grund;
    g_tabellen = std::move(sicher);
    g_grund.clear();
    return g_grund;
}
bool da(std::string& grund) { grund = g_grund.empty() ? welt::fehler(welt::Items) : g_grund; return grund.empty(); }
void einhaengen() {
    g_fehler = 0;
    if (!g_original.empty()) return;  // bleibt eingehängt, ausgeschaltet reicht sie nur durch
    for (void** q : g_tabellen) g_original[q] = reinterpret_cast<TextFn>(q[signaturen::kItemTextPlatz]);
    for (void** q : g_tabellen) { void* alt = nullptr; spiel::einhaengen({{q + signaturen::kItemTextPlatz}, ""}, reinterpret_cast<void*>(meinText), &alt); }
}
void an() {
    if (g_fehler >= kAufgeben) { g_bis = 0; throw std::runtime_error("reading the item failed"); }
    g_bis = GetTickCount64() + 1000;
}
std::string diagnose() { return "Haltbarkeit im Text: " + std::to_string(g_tabellen.size()) + " Item-Arten, " + std::to_string(g_zeilen) + " Zeilen"; }

}  // namespace itemtext
