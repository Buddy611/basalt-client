#include "klang.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "../gemeinsam/dateien.h"

namespace klang {
namespace {
constexpr int kRate = 22050;
struct Note { float hz, ab, dauer, laut; };  // Zeiten in Sekunden

std::vector<Note> noten(Ton t) {
    switch (t) {
    case Klick: return {{1150, 0, .035f, .45f}};
    case Auf: return {{392, 0, .11f, .5f}, {587, .05f, .16f, .5f}};
    case Zu: return {{587, 0, .10f, .45f}, {392, .05f, .15f, .45f}};
    case An: return {{659, 0, .09f, .55f}, {988, .07f, .18f, .55f}};
    case Aus: return {{659, 0, .09f, .5f}, {440, .07f, .17f, .5f}};
    case Fehler: return {{196, 0, .11f, .7f}, {185, .13f, .17f, .7f}};
    default: return {};
    }
}
struct Aufnahme { int rate = 0; std::vector<std::int16_t> p; };
// Minecrafts Klänge sind FSB5-Dateien mit FADPCM: Blöcke zu 140 Byte, je 256 Werte zu 4 Bit
Aufnahme lesen(const std::wstring& pfad) {
    std::string s;
    if (!dateien::lesen(pfad, s) || s.size() < 80 || s.size() > 4000000 || s.compare(0, 4, "FSB5")) return {};
    auto zahl = [&](size_t wo, auto v) { if (wo + sizeof v <= s.size()) std::memcpy(&v, s.data() + wo, sizeof v); return v; };
    const size_t kopf = zahl(12, 0u), namen = zahl(16, 0u), ab = 60 + kopf + namen;
    const auto angaben = zahl(60, std::uint64_t{0});
    if (zahl(8, 0u) != 1 || zahl(24, 0u) != 16 || kopf > 4096 || namen > 4096 || ab >= s.size() || (angaben >> 5 & 3) != 0) return {};  // ein Klang, FADPCM, Mono
    static constexpr int kRaten[]{4000, 8000, 11000, 11025, 16000, 22050, 24000, 32000, 44100, 48000};
    Aufnahme a;
    if (const size_t n = angaben >> 1 & 15; n < std::size(kRaten)) a.rate = kRaten[n];
    bool weiter = angaben & 1;
    for (size_t wo = 68; weiter && wo + 4 <= 60 + kopf;) {  // Zusätze: 2 = andere Rate
        const unsigned z = zahl(wo, 0u), lang = z >> 1 & 0xFFFFFF;
        if (z >> 25 == 2) a.rate = zahl(wo + 4, 0);
        weiter = z & 1; wo += 4 + static_cast<size_t>(lang);
    }
    const size_t gesamt = static_cast<size_t>(angaben >> 34);
    if (a.rate < 4000 || a.rate > 96000 || gesamt > 200000) return {};
    static constexpr int kStufen[7][2]{{0, 0}, {60, 0}, {122, 60}, {115, 52}, {98, 55}, {0, 0}, {0, 0}};
    for (size_t block = ab; block + 140 <= s.size() && a.p.size() < gesamt; block += 140) {
        const unsigned stufen = zahl(block, 0u), schub = zahl(block + 4, 0u);
        int h1 = zahl(block + 8, std::int16_t{0}), h2 = zahl(block + 10, std::int16_t{0});
        for (unsigned i = 0; i < 256; ++i) {
            const unsigned teil = i / 32 * 4, vier = zahl(block + 12 + i / 8 * 4, 0u) >> i % 8 * 4 & 15;
            const auto& c = kStufen[(stufen >> teil & 15) % 7];
            const int roh = static_cast<int>(vier << 28) >> (22 - static_cast<int>(schub >> teil & 15)), w = std::clamp((roh - h2 * c[1] + h1 * c[0]) >> 6, -32768, 32767);
            a.p.push_back(static_cast<std::int16_t>(w)); h2 = h1; h1 = w;
        }
    }
    // Vor dem Klick liegt fast stille Zeit, die wäre hier nur eine Verzögerung
    int spitze = 0;
    for (const int v : a.p) spitze = std::max(spitze, std::abs(v));
    if (spitze < 500) return {};
    size_t von = 0, bis = a.p.size();
    while (von < bis && std::abs(a.p[von]) < spitze / 10) ++von;
    while (bis > von && std::abs(a.p[bis - 1]) < spitze / 500) --bis;
    a.p.assign(a.p.begin() + static_cast<std::ptrdiff_t>(von > 40 ? von - 40 : 0), a.p.begin() + static_cast<std::ptrdiff_t>(bis));
    a.p.push_back(0);
    return a;
}
const Aufnahme& klick() {
    static const Aufnahme a = [] {
        std::wstring o = dateien::umgebung(L"JAVACLIENT_TESTORDNER").empty() ? L"" : dateien::umgebung(L"BASALT_PACKS");
        if (o.empty()) { o = dateien::modulPfad(nullptr); o = o.substr(0, o.find_last_of(L'\\')) + L"\\data\\resource_packs"; }
        Aufnahme b = lesen(o + L"\\vanilla\\sounds\\random\\click.fsb");
        dateien::log(dateien::datenOrdner(), b.p.empty() ? "Töne: Minecrafts Klick nicht lesbar, eigene Töne" : "Töne: Minecrafts Klick");
        return b;
    }();
    return a;
}
std::vector<std::uint8_t> wav(int rate, const std::vector<std::int16_t>& p) {
    const auto zahl = static_cast<std::uint32_t>(p.size());
    std::vector<std::uint8_t> d(44 + zahl * 2);
    auto setze = [&](size_t wo, auto v) { std::memcpy(d.data() + wo, &v, sizeof v); };
    std::memcpy(d.data(), "RIFF", 4); setze(4, 36 + zahl * 2); std::memcpy(d.data() + 8, "WAVEfmt ", 8); setze(16, std::uint32_t{16}); setze(20, std::uint16_t{1}); setze(22, std::uint16_t{1});
    setze(24, static_cast<std::uint32_t>(rate)); setze(28, static_cast<std::uint32_t>(rate) * 2); setze(32, std::uint16_t{2}); setze(34, std::uint16_t{16}); std::memcpy(d.data() + 36, "data", 4); setze(40, zahl * 2);
    std::memcpy(d.data() + 44, p.data(), p.size() * 2);
    return d;
}
// Fertige WAV-Datei im Speicher. An etwas heller, Aus und Fehler dunkler, wie bei Hebeln und Knöpfen im Spiel.
// Ersatz: weiche Dreieckswelle, die schnell leiser wird
std::vector<std::uint8_t> datei(Ton t, int lautstaerke) {
    if (const Aufnahme& a = klick(); !a.p.empty()) {
        static constexpr float kHoehe[Zahl]{1, 1, 1, .9f, 1.15f, .85f, .6f};
        std::vector<std::int16_t> p(a.p.size());
        for (size_t i = 0; i < p.size(); ++i) p[i] = static_cast<std::int16_t>(static_cast<float>(a.p[i]) * static_cast<float>(lautstaerke) / 100 * .7f);
        return wav(static_cast<int>(static_cast<float>(a.rate) * kHoehe[t]), p);
    }
    const auto n = noten(t);
    float ende = 0;
    for (auto& q : n) ende = std::fmax(ende, q.ab + q.dauer);
    const auto zahl = static_cast<std::uint32_t>((ende + .02f) * kRate);
    std::vector<std::int16_t> p(zahl);
    const float laut = static_cast<float>(lautstaerke) / 100 * .5f;
    for (std::uint32_t i = 0; i < zahl; ++i) {
        float s = 0;
        const float zeit = static_cast<float>(i) / kRate;
        for (auto& q : n) {
            const float z = zeit - q.ab;
            if (z < 0 || z > q.dauer) continue;
            const float phase = z * q.hz - std::floor(z * q.hz), huelle = std::fmin(1.f, z / .003f) * (1 - z / q.dauer) * std::exp(-z / q.dauer * 2);
            s += (1 - 4 * std::fabs(phase - .5f)) * huelle * q.laut;
        }
        p[i] = static_cast<std::int16_t>(std::fmax(-1.f, std::fmin(1.f, s * laut)) * 32000);
    }
    return wav(kRate, p);
}

std::atomic<int> g_dran{0};  // Ton + 16 * Lautstärke
HANDLE g_da = nullptr;
DWORD WINAPI faden(void*) {
    std::vector<std::uint8_t> laeuft;  // Windows liest daraus, solange der Ton läuft
    for (;;) {
        WaitForSingleObject(g_da, INFINITE);
        const int d = g_dran.exchange(0);
        if (!d) continue;
        auto neu = datei(static_cast<Ton>(d % 16), d / 16);
        PlaySoundW(nullptr, nullptr, 0);  // erst anhalten, dann darf der alte Speicher weg
        laeuft = std::move(neu);
        PlaySoundW(reinterpret_cast<LPCWSTR>(laeuft.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
    }
}
}  // namespace

void spiele(Ton t, int lautstaerke) {
    if (t <= Keiner || t >= Zahl || lautstaerke <= 0) return;
    static const std::wstring test = dateien::umgebung(L"JAVACLIENT_TESTORDNER");
    if (!test.empty()) {  // im Test bleibt der PC still, die Töne liegen als Dateien da
        const auto d = datei(t, lautstaerke);
        dateien::schreiben(test + L"\\ton-" + std::to_wstring(t) + L".wav", std::string(d.begin(), d.end()));
        return;
    }
    static const bool bereit = [] {
        g_da = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        const HANDLE h = g_da ? CreateThread(nullptr, 0, faden, nullptr, 0, nullptr) : nullptr;
        if (h) CloseHandle(h);
        return h != nullptr;
    }();
    if (!bereit) return;
    g_dran = t + 16 * lautstaerke;
    SetEvent(g_da);
}
}  // namespace klang
