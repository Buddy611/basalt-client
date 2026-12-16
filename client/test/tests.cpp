#include <cstdio>
#include <stdexcept>
#include "../src/client/neustart.h"
#include "../src/client/teile.h"
#include "../src/client/update.h"
#include "../src/client/erzeugt/themen.h"

static int fehler = 0;
#define PRUEFE(x) do { if (!(x)) { ++fehler; std::printf("FEHLER Zeile %d: %s\n", __LINE__, #x); } } while (0)

using schutz::Absturzschutz;
using schutz::Stufe;

static std::wstring g_basis;
static std::wstring frisch(const wchar_t* n) {
    std::wstring o = g_basis + L"\\" + n;
    CreateDirectoryW(o.c_str(), nullptr);
    return o;
}
static void beenden(const Absturzschutz& s) {
    CloseHandle(CreateFileW(s.endeDatei().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr));
}
static json::Wert j(const char* s) { json::Wert w; PRUEFE(json::lesen(s, w)); return w; }

static void jsonTests() {
    json::Wert w = j(R"({"a":[1,2.5,-3],"b":{"c":"x\"\u00e4\ud83d\ude00"},"d":true,"e":null})"), z;
    PRUEFE(w.finde("b")->text("c") == "x\"\xC3\xA4\xF0\x9F\x98\x80");
    std::string s; json::schreiben(w, s);
    PRUEFE(json::lesen(s, z));
    std::string s2; json::schreiben(z, s2); PRUEFE(s == s2);
    for (const char* k : {"", "{", "{\"a\":1,}", "{\"a\" 1}", "[1", "\"x", "{} x", "nul", "\"\\ud800\""})
        PRUEFE(!json::lesen(k, z));
    PRUEFE(!json::lesen(std::string(5000, '['), z));
}

static void updateTests() {
    using update::neuer;
    PRUEFE(neuer("1.0.4", "1.0.3")); PRUEFE(neuer("1.0.10", "1.0.9")); PRUEFE(neuer("2.0.0", "1.9.9"));
    PRUEFE(!neuer("1.0.3", "1.0.3")); PRUEFE(!neuer("1.0.2", "1.0.3"));
    for (const char* k : {"", "9", "9.9", "9.9.9.9", "9..9", "9.9.", ".9.9", "9.9.x", "v9.9.9", "9.9.9999999999"}) PRUEFE(!neuer(k, "1.0.3"));
}

static void schutzTests() {
    const auto o = frisch(L"schutz");
    { Absturzschutz s(o); PRUEFE(s.beginnen("v1") == Stufe::Alles); s.teilLaedt("x"); }            // stirbt in x
    { Absturzschutz s(o); PRUEFE(s.beginnen("v1") == Stufe::Alles); PRUEFE(!s.gesperrt("x").empty());
      PRUEFE(s.gesperrt("y").empty()); s.laeuft(); }                                                // stirbt wieder
    { Absturzschutz s(o); PRUEFE(s.beginnen("v1") == Stufe::NurKern); s.laeuft(); }                 // und wieder
    { Absturzschutz s(o); PRUEFE(s.beginnen("v1") == Stufe::OhneClient); }
    { Absturzschutz s(o); PRUEFE(s.beginnen("v1") == Stufe::OhneClient); }                          // bleibt so
    { Absturzschutz s(o); PRUEFE(s.beginnen("v2") == Stufe::Alles); PRUEFE(s.gesperrt("x").empty()); s.laeuft(); beenden(s); }
    { Absturzschutz s(o); PRUEFE(s.beginnen("v2") == Stufe::Alles); PRUEFE(s.meldung.empty()); s.laeuft(); s.stabil(); }
    { Absturzschutz s(o); PRUEFE(s.beginnen("v2") == Stufe::Alles); PRUEFE(s.meldung.empty()); s.abgestuerzt(); beenden(s); }
    { Absturzschutz s(o); s.beginnen("v2"); PRUEFE(!s.meldung.empty()); s.stabil(); }               // echter Absturz zählt immer
    dateien::schreiben(o + L"\\zustand.json", "{kaputt");
    { Absturzschutz s(o); PRUEFE(s.beginnen("v2") == Stufe::Alles); }
}

static teile::Teil teil(const char* n, int& z, bool kern = false) {
    teile::Teil t; t.name = n; t.kern = kern; t.starten = [&z] { ++z; }; return t;
}

static void teileTests() {
    const auto o = frisch(L"teile");
    Absturzschutz s(o); s.beginnen("v1");
    int a = 0, b = 0, c = 0, d = 0, e = 0, f = 0;
    teile::Verwaltung v(o, s);
    v.hinzu(teil("gut", a));
    v.hinzu(teil("fehler", b));
    v.hinzu(teil("pruefung", c));
    v.hinzu(teil("aus", d));
    auto wirft = teil("wirft", e); wirft.starten = [] { throw std::runtime_error("boese"); }; v.hinzu(wirft);
    auto fehlt = teil("fehlt", e); fehlt.pruefen = [](std::string& g) { g = "Signatur fehlt"; return false; }; v.hinzu(fehlt);
    v.hinzu(teil("danach", f));
    v.alleStarten(j(R"({"teile":{"aus":{"an":false}},"entwickler":{"kaputt":{"fehler":"fehler","pruefung":"pruefung"}}})"), false);
    const auto& l = v.liste();
    using Z = teile::Zustand;
    PRUEFE(l[0].zustand == Z::An && a == 1);
    PRUEFE(l[1].zustand == Z::Defekt && l[1].grund == "Exception 0xC0000005" && b == 0);
    PRUEFE(l[2].zustand == Z::Defekt && c == 0);
    PRUEFE(l[3].zustand == Z::Aus && d == 0);
    PRUEFE(l[4].zustand == Z::Defekt && l[4].grund == "boese");
    PRUEFE(l[5].zustand == Z::Defekt && l[5].grund == "Signatur fehlt" && e == 0);
    PRUEFE(l[6].zustand == Z::An && f == 1);

    int k = 0, m = 0;
    teile::Verwaltung nur(o, s);
    nur.hinzu(teil("kern", k, true)); nur.hinzu(teil("modul", m));
    nur.alleStarten(j("{}"), true);
    PRUEFE(k == 1 && m == 0);
}

static void einstellungenTests() {
    const auto o = frisch(L"einst");
    const auto p = o + L"\\einstellungen.json";
    auto w = teile::einstellungenLaden(o);
    PRUEFE(w.finde("teile"));
    w["probe"] = json::Wert(1); PRUEFE(teile::einstellungenSpeichern(o, w));
    w["probe"] = json::Wert(2); PRUEFE(teile::einstellungenSpeichern(o, w));
    dateien::schreiben(p, "kaputt");
    PRUEFE(teile::einstellungenLaden(o).zahl("probe") == 1);   // aus der Sicherung
    PRUEFE(dateien::gibtEs(p + L".defekt"));
    PRUEFE(teile::einstellungenLaden(o).zahl("probe") == 1);   // und wieder heil gespeichert
}

static void optionenTests() {
    const std::string alt = "mp_username:Ich\r\ngfx_gamma:1\r\nkeyboard_type_0_key.chat:84,13\r\nlast_xuid:5\r\naudio_main:0.5";
    int n = 0;
    const auto w = j(R"({"gfx_gamma":"0.2","keyboard_type_0_key.chat":"66","last_xuid":"9","mp_username":"X","audio_main":"0.5","gfx_neu":"1"})");
    PRUEFE(neustart::eintragen(alt, w, n) == "mp_username:Ich\r\ngfx_gamma:0.2\r\nkeyboard_type_0_key.chat:66\r\nlast_xuid:5\r\naudio_main:0.5" && n == 2);
    PRUEFE(neustart::eintragen(alt, j(R"({"gfx_gamma":"1\nlast_xuid:9"})"), n) == alt && n == 0);  // keine neuen Zeilen einschleusen
    PRUEFE(neustart::eintragen(alt, j("{}"), n) == alt);
    PRUEFE(design::toenen(0x48494A, design::kThemen[0]) == 0x48494A && design::toenen(0xFFFFFF, design::kThemen[1]) == 0xFFFFFF && design::toenen(0, design::kThemen[1]) == 0);
}

int wmain(int n, wchar_t** a) {
    if (n < 2) return 2;
    g_basis = a[1];
    jsonTests(); updateTests(); schutzTests(); teileTests(); einstellungenTests(); optionenTests();
    std::printf(fehler ? "%d Fehler\n" : "Alle Einzeltests bestanden\n", fehler);
    return fehler ? 1 : 0;
}
