#include "shulker.h"
#include <atomic>
#include <mutex>
#include <stdexcept>
#include <vector>
#include "signaturen.h"
#include "suche.h"

namespace shulker {
namespace {
using namespace suche;

Funde g_funde;
struct Stellen { int zusatz, artPlatz, hinweis; void *byte, *text, *liste; } g;
using TextFn = void(__fastcall*)(void*, const void*, void*, std::string*, bool);
using HinweisFn = int(__fastcall*)(void*, void*, void*, void*);
TextFn g_textFn;
HinweisFn g_hinweisFn;

struct RohFach { char name[64]; int anzahl; };
struct RohInhalt { bool da; RohFach fach[27]; };
struct Name { const char* t; size_t n; };

__declspec(guard(nocf)) const void* tag(void* fn, const void* zusatz, Name n) { return reinterpret_cast<const void*(__fastcall*)(const void*, const Name*)>(fn)(zusatz, &n); }
void inhaltRoh(const void* stapel, RohInhalt& r) {
    const void* zusatz = lesen<void*>(stapel, g.zusatz);
    const void* liste = zusatz ? tag(g.liste, zusatz, {"Items", 5}) : nullptr;
    if (!liste) return;
    void* const* von = lesen<void* const*>(liste, 8);
    void* const* bis = lesen<void* const*>(liste, 0x10);
    if (!von || bis < von || bis - von > 64) return;
    for (; von < bis; ++von) {
        if (!*von || static_cast<unsigned char>(reinterpret_cast<ULONGLONG>(ruf(*von, g.artPlatz))) != 10) continue;
        const void *fach = tag(g.byte, *von, {"Slot", 4}), *anzahl = tag(g.byte, *von, {"Count", 5}), *name = tag(g.text, *von, {"Name", 4});
        const int nr = fach ? lesen<unsigned char>(fach, 8) : 99;
        if (nr >= 27 || !anzahl || !name) continue;
        const Byte* t = static_cast<const Byte*>(name) + 8;
        const size_t n = lesen<size_t>(t, 16), platz = lesen<size_t>(t, 24);
        if (!n || n >= sizeof r.fach[nr].name || platz < n) continue;
        std::memcpy(r.fach[nr].name, platz > 15 ? lesen<const Byte*>(t, 0) : t, n);
        r.fach[nr].anzahl = lesen<unsigned char>(anzahl, 8);
        r.da = r.da || r.fach[nr].anzahl;
    }
}
std::atomic<ULONGLONG> g_wo{0};
int merke(EXCEPTION_POINTERS* e) { g_wo = reinterpret_cast<ULONGLONG>(e->ExceptionRecord->ExceptionAddress); return EXCEPTION_EXECUTE_HANDLER; }
bool inhaltSicher(const void* stapel, RohInhalt& r) { __try { inhaltRoh(stapel, r); return true; } __except (merke(GetExceptionInformation())) { return false; } }
struct RohText { size_t n; char t[2000]; };
void textRoh(const void* wo, RohText& r) {
    const size_t n = lesen<size_t>(wo, 16), platz = lesen<size_t>(wo, 24);
    if (n > sizeof r.t || platz < n) return;
    std::memcpy(r.t, platz > 15 ? lesen<const char*>(wo, 0) : static_cast<const char*>(wo), n);
    r.n = n;
}
bool textSicher(const void* wo, RohText& r) { __try { textRoh(wo, r); return true; } __except (merke(GetExceptionInformation())) { return false; } }

// Ohne Farbzeichen (§x) und Leerraum: die Oberfläche kann beides noch ändern
std::string nurText(const RohText& r) {
    std::string s;
    for (size_t i = 0; i < r.n; ++i) {
        const auto c = static_cast<unsigned char>(r.t[i]);
        if (c == 0xC2 && i + 1 < r.n && static_cast<unsigned char>(r.t[i + 1]) == 0xA7) { i += 2; continue; }
        if (c > ' ') s += r.t[i];
    }
    return s;
}

struct Kiste { std::string text; Inhalt inhalt; ULONGLONG zeit; };
std::mutex g_sperre;
std::vector<Kiste> g_kisten;
std::string g_hinweis; ULONGLONG g_hinweisZeit = 0;
std::atomic<int> g_fehler{0};
std::atomic<unsigned> g_texte{0}, g_hinweise{0};
constexpr int kAufgeben = 3;

bool gleich(const Inhalt& a, const RohInhalt& b) {
    for (int i = 0; i < 27; ++i) if (a.fach[i].anzahl != b.fach[i].anzahl || a.fach[i].name != b.fach[i].name) return false;
    return true;
}
void __fastcall meinText(void* item, const void* stapel, void* level, std::string* aus, bool mehr) {
    g_textFn(item, stapel, level, aus, mehr);
    if (g_fehler >= kAufgeben || !stapel || !aus) return;
    RohInhalt r{};
    static thread_local RohText t;
    t.n = 0;
    if (!inhaltSicher(stapel, r) || !textSicher(aus, t)) { ++g_fehler; return; }
    ++g_texte;
    if (!r.da) return;
    std::string s = nurText(t);
    if (s.empty()) return;
    const ULONGLONG jetzt = GetTickCount64();
    std::lock_guard sp(g_sperre);
    for (auto& k : g_kisten) if (k.text == s && gleich(k.inhalt, r)) { k.zeit = jetzt; return; }
    if (g_kisten.size() >= 80) g_kisten.erase(std::min_element(g_kisten.begin(), g_kisten.end(), [](const Kiste& a, const Kiste& b) { return a.zeit < b.zeit; }));
    Kiste k{std::move(s), {}, jetzt};
    for (int i = 0; i < 27; ++i) k.inhalt.fach[i] = {r.fach[i].name, r.fach[i].anzahl};
    g_kisten.push_back(std::move(k));
}
int __fastcall meinHinweis(void* selbst, void* feld, void* klient, void* e) {
    const int erg = g_hinweisFn(selbst, feld, klient, e);
    if (g_fehler >= kAufgeben || !selbst) return erg;
    static thread_local RohText t;
    t.n = 0;
    if (!textSicher(static_cast<const Byte*>(selbst) + g.hinweis, t)) { ++g_fehler; return erg; }
    ++g_hinweise;
    std::string s = nurText(t);
    if (s.empty()) return erg;
    std::lock_guard sp(g_sperre);
    g_hinweis = std::move(s);
    g_hinweisZeit = GetTickCount64();
    return erg;
}
}  // namespace

const Funde& suchen(const unsigned char* basis) {
    g_funde = {spiel::finde(basis, signaturen::kKisteText, 1, nullptr), spiel::finde(basis, signaturen::kHinweis, 1, nullptr), ""};
    g = {};
    auto eine = [&](const char* sig) -> const Byte* { const auto t = imCode(basis, sig, 2); return t.size() == 1 ? t[0] : nullptr; };
    auto& f = g_funde.fehler;
    if (!(f = g_funde.text.fehler).empty() || !(f = g_funde.hinweis.fehler).empty()) return g_funde;
    f = "shulker box looks different in this Minecraft version";
    const Byte *kiste = eine(signaturen::kKisteText), *art = eine(signaturen::kTagArt), *hinweis = eine(signaturen::kHinweisText), *b = eine(signaturen::kTagByte), *t = eine(signaturen::kTagText), *l = eine(signaturen::kTagListe);
    if (!kiste || !art || !hinweis || !b || !t || !l || anfang(basis, hinweis) != static_cast<const Byte*>(*g_funde.hinweis.plaetze[0])) return g_funde;
    g.zusatz = kiste[signaturen::kKisteZusatz]; g.artPlatz = art[signaturen::kTagArtPlatz]; g.hinweis = hinweis[signaturen::kHinweisFeld];
    g.byte = const_cast<Byte*>(anfang(basis, b)); g.text = const_cast<Byte*>(anfang(basis, t)); g.liste = const_cast<Byte*>(anfang(basis, l));
    // Der Text muss ein std::string sein: Länge und Platz stehen 16 und 24 Byte dahinter
    if (g.byte && g.text && g.liste && g.zusatz % 8 == 0 && g.artPlatz % 8 == 0 && hinweis[signaturen::kHinweisLaenge] == g.hinweis + 16 && hinweis[signaturen::kHinweisPlatz] == g.hinweis + 24) f.clear();
    return g_funde;
}
bool da(std::string& grund) { grund = g_funde.fehler; return grund.empty(); }
void einhaengen() {
    g_fehler = 0;
    spiel::einhaengen(g_funde.text, reinterpret_cast<void*>(meinText), reinterpret_cast<void**>(&g_textFn));
    spiel::einhaengen(g_funde.hinweis, reinterpret_cast<void*>(meinHinweis), reinterpret_cast<void**>(&g_hinweisFn));
}
bool gezeigt(Inhalt& aus) {
    if (g_fehler >= kAufgeben) {
        char b[96];
        std::snprintf(b, sizeof b, "reading the shulker box failed at 0x%llX", g_wo - reinterpret_cast<ULONGLONG>(GetModuleHandleW(nullptr)));
        throw std::runtime_error(b);
    }
    std::lock_guard sp(g_sperre);
    if (!g_hinweisZeit || GetTickCount64() - g_hinweisZeit > 200) return false;
    const Kiste* k = nullptr;
    for (auto& q : g_kisten) if (g_hinweis.find(q.text) != std::string::npos && (!k || q.zeit > k->zeit)) k = &q;
    if (!k) return false;
    // Zwei Kisten mit gleichem Text, aber anderem Inhalt, gerade beide abgefragt: nicht raten, welche gemeint ist
    for (auto& q : g_kisten) if (&q != k && q.text == k->text && k->zeit - q.zeit < 100) return false;
    aus = k->inhalt;
    return true;
}
std::string diagnose() {
    char b[120];
    std::snprintf(b, sizeof b, "Shulkerkisten: Text %u-mal, Hinweis %u-mal gelesen%s", g_texte.load(), g_hinweise.load(), g_fehler >= kAufgeben ? " (abgebrochen)" : "");
    return b;
}

}  // namespace shulker
