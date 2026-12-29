#include "weltrahmen.h"
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include "signaturen.h"
#include "spiel.h"
#include "suche.h"
#include "welt.h"

namespace weltrahmen {
namespace {
using namespace suche;

struct Orte {
    const Byte *frage = nullptr, *pruefung = nullptr;            // hierhin kehrt die Abfrage zurück, Anfang der Funktion „hat dieser Block einen Rahmen?“
    void *beginn = nullptr, *punkt = nullptr, *ausgeben = nullptr;
    int bild = 0, stift = 0, farbe = 0, kamera = 0, versatz = 0, material = 0;
} g;
spiel::Fund g_fund;
int(__fastcall* g_echt)(void*);
std::mutex g_sperre;
Werte g_werte;
ULONGLONG g_zeit = 0, g_linienZeit = 0;
Quelle g_quelle;
float g_hoehe = 1080;
std::atomic<bool> g_kaputt{false};
std::atomic<unsigned> g_zahl{0};

constexpr int kToene = 24, kStuecke = 6;
struct Strich { float p[3], q[3]; int ton; float jeBlock; };

// Unsichtbar, aber die angekündigte Zahl der Punkte muss stimmen. Eigene Funktion, denn guard(nocf) gilt nicht für ein Lambda darin (Absturz im Spiel, 29.12.2026)
__declspec(guard(nocf)) void leerRoh(void* stift, const float* ab, const Strich& s) {
    const auto punkt = reinterpret_cast<void(__fastcall*)(void*, float, float, float)>(g.punkt);
    for (int i = 0; i < 8; ++i) punkt(stift, s.p[0] - ab[0], s.p[1] - ab[1], s.p[2] - ab[2]);
}
// Rechteck, das zur Kamera zeigt, von beiden Seiten. Alles relativ zur Kamera
__declspec(guard(nocf)) void strichRoh(void* stift, const float* ab, const Strich& s) {
    const float jeBlock = s.jeBlock;
    const auto punkt = reinterpret_cast<void(__fastcall*)(void*, float, float, float)>(g.punkt);
    float r[3], lang = 0;
    for (int i = 0; i < 3; ++i) { r[i] = s.q[i] - s.p[i]; lang += r[i] * r[i]; }
    lang = std::sqrt(lang);
    if (lang < 1e-5f) { leerRoh(stift, ab, s); return; }
    for (float& v : r) v /= lang;
    float ecke[4][3];
    for (int e = 0; e < 2; ++e) {
        const float* o = e ? s.q : s.p;
        const float weit = std::max(.05f, std::sqrt(o[0] * o[0] + o[1] * o[1] + o[2] * o[2])), halb = weit * jeBlock;
        float seite[3]{r[1] * o[2] - r[2] * o[1], r[2] * o[0] - r[0] * o[2], r[0] * o[1] - r[1] * o[0]};
        const float n = std::sqrt(seite[0] * seite[0] + seite[1] * seite[1] + seite[2] * seite[2]);
        if (n < 1e-6f) { leerRoh(stift, ab, s); return; }  // man blickt genau an der Linie entlang
        const float naeher = 1 - std::min(.3f, std::min(3 * halb + .003f, .03f) / weit);  // ein Hauch zur Kamera, sonst steckt die halbe Linie im Block
        for (int i = 0; i < 3; ++i) {
            const float m = (o[i] + (e ? r[i] : -r[i]) * halb) * naeher, h = seite[i] / n * halb;  // etwas länger, damit die Ecken zu sind
            ecke[e ? 2 : 0][i] = m + (e ? h : -h) - ab[i]; ecke[e ? 3 : 1][i] = m + (e ? -h : h) - ab[i];
        }
    }
    for (int i : {0, 1, 2, 3, 3, 2, 1, 0}) punkt(stift, ecke[i][0], ecke[i][1], ecke[i][2]);
}
__declspec(guard(nocf)) void malenRoh(void* maler, void* kontext, const Strich* s, int zahl, const Farbe* toene, int toeneZahl) {
    void* bild = lesen<void*>(kontext, g.bild);
    void* stift = lesen<void*>(bild, g.stift);
    float *farbe = lesen<float*>(bild, g.farbe), ab[3];
    for (int i = 0; i < 3; ++i) ab[i] = lesen<float>(stift, g.versatz + 4 * i);
    for (int t = 0; t < toeneZahl; ++t) {
        int n = 0;
        for (int i = 0; i < zahl; ++i) n += s[i].ton == t;
        if (!n) continue;
        reinterpret_cast<void(__fastcall*)(void*, void*, int, int, bool)>(g.beginn)(stift, nullptr, 1, n * 8, false);  // 1 = Vierecke
        for (int i = 0; i < zahl; ++i) if (s[i].ton == t) strichRoh(stift, ab, s[i]);
        std::memcpy(farbe, &toene[t], 16);
        reinterpret_cast<Byte*>(farbe)[16] = 1;  // geändert
        unsigned long long ohneBild[4]{};
        reinterpret_cast<void(__fastcall*)(void*, void*, void*, void*)>(g.ausgeben)(bild, stift, static_cast<Byte*>(maler) + g.material, ohneBild);
    }
}
bool malenSicher(void* maler, void* kontext, const Strich* s, int zahl, const Farbe* toene, int toeneZahl) {
    __try { malenRoh(maler, kontext, s, zahl, toene, toeneZahl); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool kameraSicher(void* maler, float (&k)[3]) {
    __try { for (int i = 0; i < 3; ++i) k[i] = lesen<float>(maler, g.kamera + 4 * i); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void zurueck(CONTEXT& c) {  // ein Aufruf nach oben, mit dem Inhalt der gesicherten Register
    DWORD64 basis = 0, rahmen = 0;
    void* daten = nullptr;
    if (auto* f = RtlLookupFunctionEntry(c.Rip, &basis, nullptr)) RtlVirtualUnwind(UNW_FLAG_NHANDLER, basis, c.Rip, f, &c, &daten, &rahmen, nullptr);
    else { c.Rip = *reinterpret_cast<DWORD64*>(c.Rsp); c.Rsp += 8; }
}
Farbe ton(float w, float a) {
    auto k = [&](float v) { const float x = std::fmod(std::fmod(w + v, 1.f) + 1.f, 1.f) * 6; return std::clamp(std::abs(x - 3) - 1, 0.f, 1.f); };
    return {k(0), k(2 / 3.f), k(1 / 3.f), a};
}
// true = unser Rahmen um den Block ist gezeichnet
bool zeichne(const CONTEXT& hier, bool darfRahmen) {
    Werte w;
    Quelle quelle;
    float hoehe;
    {
        std::lock_guard s(g_sperre);
        const ULONGLONG jetzt = GetTickCount64();
        w = g_werte; hoehe = g_hoehe;
        w.an = w.an && darfRahmen && jetzt - g_zeit <= 500;
        if (jetzt - g_linienZeit <= 500) quelle = g_quelle;
    }
    std::vector<Linie> linien;
    if (quelle) try { quelle(linien); } catch (...) { linien.clear(); }  // Lesefehler meldet das Teil selbst
    if (!w.an && linien.empty()) return false;
    welt::Blick b;
    welt::Zielblock z;
    if (!welt::blick(b)) return false;
    try { w.an = w.an && welt::ziel(z); } catch (...) { w.an = false; }
    if (!w.an && linien.empty()) return false;
    const float jePunkt = std::tan(b.sichtfeld / 2);
    CONTEXT c = hier;
    zurueck(c);  // aus unserem Haken in die Prüfung: dort steht der Maler der Welt in rdi
    if (reinterpret_cast<const Byte*>(c.Rip) != g.frage) return false;
    void* maler = reinterpret_cast<void*>(c.Rdi);
    zurueck(c);  // zu ihrem Aufrufer: rdi = womit gezeichnet wird
    const Byte* p = reinterpret_cast<const Byte*>(c.Rip);
    if (p[-5] != 0xE8 || sprung(p - 4) != g.pruefung) { g_kaputt = true; return false; }
    void* kontext = reinterpret_cast<void*>(c.Rdi);
    float k[3];
    if (!kameraSicher(maler, k)) { g_kaputt = true; return false; }
    std::vector<Strich> s;
    const float zeit = static_cast<float>(GetTickCount64() % 1000000) / 1000 * static_cast<float>(w.tempo) * .05f;
    if (w.an) for (auto& e : kanten(z.teile)) {
        const int n = w.regenbogen ? kStuecke : 1;
        for (int i = 0; i < n; ++i) {
            Strich t{};
            t.jeBlock = w.dick * jePunkt / std::max(1.f, w.hoehe);
            float mitte = 0;
            for (int a = 0; a < 3; ++a) {
                const float d = e[a + 3] - e[a];
                t.p[a] = e[a] + d * static_cast<float>(i) / static_cast<float>(n) - k[a]; t.q[a] = e[a] + d * static_cast<float>(i + 1) / static_cast<float>(n) - k[a];
                mitte += e[a] + d * (static_cast<float>(i) + .5f) / static_cast<float>(n);
            }
            if (w.regenbogen) t.ton = std::clamp(static_cast<int>((std::fmod(std::fmod(mitte * .2f - zeit, 1.f) + 1.f, 1.f)) * kToene), 0, kToene - 1);  // Farbe hängt am Ort, so laufen die Ecken zusammen
            s.push_back(t);
        }
    }
    std::vector<Farbe> toene(1, w.farbe);
    if (w.regenbogen) { toene.clear(); for (int i = 0; i < kToene; ++i) toene.push_back(ton((static_cast<float>(i) + .5f) / kToene, w.farbe.a)); }
    const bool mitRahmen = !s.empty();
    for (auto& q : linien) {
        Strich t{};
        float weit[2]{};
        for (int a = 0; a < 3; ++a) { t.p[a] = q.p[a] - k[a]; t.q[a] = q.q[a] - k[a]; weit[0] += t.p[a] * t.p[a]; weit[1] += t.q[a] * t.q[a]; }
        // Zur Kamera hin verkleinert sieht eine Linie genauso aus, liegt aber vor allem anderen
        if (const float mal = .4f / std::sqrt(std::max(weit[0], weit[1])); q.nah && mal < 1) for (int a = 0; a < 3; ++a) { t.p[a] *= mal; t.q[a] *= mal; }
        size_t f = 0;
        while (f < toene.size() && std::memcmp(&toene[f], &q.farbe, sizeof(Farbe))) ++f;
        if (f == toene.size()) toene.push_back(q.farbe);
        t.ton = static_cast<int>(f); t.jeBlock = q.dick * jePunkt / std::max(1.f, hoehe);
        s.push_back(t);
    }
    if (s.empty()) return false;
    if (!malenSicher(maler, kontext, s.data(), static_cast<int>(s.size()), toene.data(), static_cast<int>(toene.size()))) { g_kaputt = true; return false; }
    ++g_zahl;
    return mitRahmen;
}
// Minecraft fragt hier eine Einstellung, bei „ja“ bekommt der Block keinen Rahmen. Genau das antworten wir, wenn unserer gezeichnet ist
__declspec(noinline) int __fastcall meineFrage(void* selbst) {
    const void* von = _ReturnAddress();
    const int echt = g_echt(selbst);
    if (von != g.frage || g_kaputt) return echt;
    CONTEXT c;
    RtlCaptureContext(&c);
    bool da = false;
    try { da = zeichne(c, !(echt & 0xFF)); } catch (...) {}
    return da || !spiel::rahmenGewollt() ? 1 : echt;
}
}  // namespace

void suchen(const unsigned char* basis, const spiel::Fund& optionen) {
    g_fund = {{}, "block outline not found in this Minecraft version"};
    const auto frage = imCode(basis, signaturen::kWeltFrage, 2), kontext = imCode(basis, signaturen::kWeltKontext, 2), kamera = imCode(basis, signaturen::kWeltKamera, 2),
               aus = imCode(basis, signaturen::kWeltAus, 2), beginn = imCode(basis, signaturen::kWeltBeginn, 2), platz = imCode(basis, signaturen::kRahmenFrage, 2);
    if (!optionen.fehler.empty() || platz.size() != 1 || frage.size() != 1 || kontext.size() != 1 || kamera.size() != 1 || aus.size() != 1 || beginn.size() != 1) return;
    g_fund.fehler = "block outline looks different in this Minecraft version";
    // Alles muss zu derselben Zeichenfunktion gehören
    const Byte* malen = static_cast<const Byte*>(sprung(kontext[0] + signaturen::kWeltKontextSprung));
    if (anfang(basis, kamera[0]) != malen || anfang(basis, aus[0]) != malen) return;
    const auto bild = treffer({malen, malen + 0x80}, muster(signaturen::kWeltBild)), punkt = treffer({kamera[0], aus[0]}, muster(signaturen::kWeltPunkt), 1);
    if (bild.size() != 1 || punkt.empty()) return;
    Orte o;
    o.frage = frage[0] + signaturen::kWeltFrageZurueck; o.pruefung = anfang(basis, frage[0]);
    o.bild = bild[0][signaturen::kWeltBildFeld];
    o.stift = zahl(kamera[0] + signaturen::kWeltStift); o.versatz = zahl(kamera[0] + signaturen::kWeltVersatz); o.kamera = zahl(kamera[0] + signaturen::kWeltKameraFeld);
    o.farbe = aus[0][signaturen::kWeltFarbe]; o.material = zahl(aus[0] + signaturen::kWeltMaterial);
    o.ausgeben = sprung(aus[0] + signaturen::kWeltAusSprung); o.punkt = sprung(punkt[0] + signaturen::kWeltPunktSprung); o.beginn = const_cast<Byte*>(beginn[0]);
    // Die Abfrage steht in denselben Tabellen wie „Outline Selection“, nur an einem anderen Platz
    const int weg = zahl(platz[0] + signaturen::kRahmenFragePlatz) - zahl(frage[0] + signaturen::kWeltFragePlatz);
    if (!o.pruefung || weg % 8 || std::abs(weg) > 0x2000) return;
    for (void** p : optionen.plaetze) { void** q = p - weg / 8; if (!g_fund.plaetze.empty() && *q != *g_fund.plaetze[0]) return; g_fund.plaetze.push_back(q); }
    if (g_fund.plaetze.empty()) return;
    g = o;
    g_fund.fehler.clear();
}
bool da(std::string& grund) { return (grund = g_fund.fehler).empty(); }
void einhaengen() { g_kaputt = false; spiel::einhaengen(g_fund, reinterpret_cast<void*>(meineFrage), reinterpret_cast<void**>(&g_echt)); }
void setze(const Werte& w) {
    if (g_kaputt) throw std::exception("drawing the outline failed");
    std::lock_guard s(g_sperre);
    g_werte = w; g_zeit = GetTickCount64();
}
std::string gefunden() {
    char b[260];
    std::snprintf(b, sizeof b, "%d Tabellen, Bild +0x%X, Stift +0x%X, Farbe +0x%X, Kamera +0x%X, Versatz +0x%X, Material +0x%X, Beginn/Punkt/Ausgabe nach der Abfrage %+lld %+lld %+lld", static_cast<int>(g_fund.plaetze.size()), g.bild, g.stift, g.farbe, g.kamera, g.versatz, g.material,
                  static_cast<long long>(static_cast<const Byte*>(g.beginn) - g.frage), static_cast<long long>(static_cast<const Byte*>(g.punkt) - g.frage), static_cast<long long>(static_cast<const Byte*>(g.ausgeben) - g.frage));
    return b;
}
void setzeLinien(Quelle q, float hoehe) {
    if (g_kaputt) throw std::exception("drawing in the world failed");
    std::lock_guard s(g_sperre);
    g_quelle = std::move(q); g_hoehe = hoehe; g_linienZeit = GetTickCount64();
}
unsigned gezeichnet() { return g_zahl; }
std::vector<Kante> kanten(const std::vector<std::array<float, 6>>& teile) {
    std::vector<Kante> r;
    std::vector<float> l[3];  // Raster aus allen Teilen
    for (int a = 0; a < 3; ++a) {
        for (auto& t : teile) { l[a].push_back(t[a]); l[a].push_back(t[a + 3]); }
        std::sort(l[a].begin(), l[a].end());
        l[a].erase(std::unique(l[a].begin(), l[a].end(), [](float x, float y) { return y - x < .001f; }), l[a].end());
    }
    const int n[3]{static_cast<int>(l[0].size()) - 1, static_cast<int>(l[1].size()) - 1, static_cast<int>(l[2].size()) - 1};
    if (n[0] < 1 || n[1] < 1 || n[2] < 1) return r;
    std::vector<char> voll(static_cast<size_t>(n[0]) * n[1] * n[2]);
    auto stelle = [&](const int (&i)[3]) { return (static_cast<size_t>(i[0]) * n[1] + i[1]) * n[2] + i[2]; };
    int i[3];
    for (i[0] = 0; i[0] < n[0]; ++i[0]) for (i[1] = 0; i[1] < n[1]; ++i[1]) for (i[2] = 0; i[2] < n[2]; ++i[2])
        for (auto& t : teile) {
            bool in = true;
            for (int a = 0; a < 3; ++a) { const float m = (l[a][i[a]] + l[a][i[a] + 1]) / 2; in = in && m > t[a] && m < t[a + 3]; }
            if (in) { voll[stelle(i)] = 1; break; }
        }
    for (int a = 0; a < 3; ++a) {
        const int u = (a + 1) % 3, v = (a + 2) % 3;
        for (int iu = 0; iu <= n[u]; ++iu) for (int iv = 0; iv <= n[v]; ++iv) {
            int ab = -1;
            for (int ia = 0; ia <= n[a]; ++ia) {
                bool c[4]{};
                if (ia < n[a]) for (int e = 0; e < 4; ++e) {
                    int o[3];
                    o[a] = ia; o[u] = iu - (e & 1); o[v] = iv - (e >> 1);
                    c[e] = o[u] >= 0 && o[u] < n[u] && o[v] >= 0 && o[v] < n[v] && voll[stelle(o)];
                }
                const int zahl = c[0] + c[1] + c[2] + c[3];
                const bool knick = zahl == 1 || zahl == 3 || (zahl == 2 && c[0] == c[3]);
                if (knick && ab < 0) ab = ia;
                if (knick || ab < 0) continue;
                Kante k{};
                k[a] = l[a][ab]; k[a + 3] = l[a][ia]; k[u] = k[u + 3] = l[u][iu]; k[v] = k[v + 3] = l[v][iv];
                r.push_back(k);
                ab = -1;
            }
        }
    }
    return r;
}

}  // namespace weltrahmen
