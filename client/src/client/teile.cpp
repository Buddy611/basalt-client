#include "teile.h"

namespace teile {
namespace {

// C++-Fehler und Windows-Ausnahmen (z. B. Zugriffsfehler) getrennt abfangen
bool mitCpp(const std::function<void()>& f, std::string& grund) {
    try { f(); return true; }
    catch (const std::exception& e) { grund = e.what(); }
    // kein catch (...): das würde mit /EHa auch Zugriffsfehler schlucken, die mitSeh mit Nummer meldet
    return false;
}
bool mitSeh(const std::function<void()>& f, std::string& grund, DWORD& code) {
    code = 0;
    __try { return mitCpp(f, grund); }
    __except (code = GetExceptionCode(), code == EXCEPTION_STACK_OVERFLOW ? EXCEPTION_CONTINUE_SEARCH : EXCEPTION_EXECUTE_HANDLER) { return false; }
}

json::Wert standard() {
    json::Wert w = json::Wert::neuesObjekt();
    w["version"] = json::Wert(1);
    w["teile"] = json::Wert::neuesObjekt();
    w["entwickler"]["kaputt"] = json::Wert::neuesObjekt();
    return w;
}

}  // namespace

bool geschuetzt(const std::function<void()>& f, std::string& grund) {
    DWORD code = 0;
    if (mitSeh(f, grund, code)) return true;
    if (code) { char b[48]; std::snprintf(b, sizeof b, "Exception 0x%08lX", code); grund = b; }
    return false;
}
std::string kaputtSchalter(const json::Wert& e, const std::string& name) {
    const json::Wert* ent = e.finde("entwickler");
    const json::Wert* kap = ent ? ent->finde("kaputt") : nullptr;
    return kap ? kap->text(name) : "";
}

void Verwaltung::einenStarten(Teil& t, const json::Wert& e, bool nurKern) {
    const json::Wert* alle = e.finde("teile");
    const json::Wert* mein = alle ? alle->finde(t.name) : nullptr;
    if (mein && !mein->wahr("an", true)) { t.grund = "turned off in settings"; return; }
    if (nurKern && !t.kern) { t.grund = "off after two crashes"; return; }
    if (const std::string g = schutz_.gesperrt(t.name); !g.empty()) { t.zustand = Zustand::Defekt; t.grund = g; return; }

    // Entwicklerschalter: "pruefung" = Voraussetzung fehlt, "fehler" = Zugriffsfehler beim Start,
    // "absturz" = echter Absturz, "betrieb" = Fehler beim Zeichnen (siehe menue.cpp)
    const std::string kaputt = kaputtSchalter(e, t.name);

    if (!schutz_.teilLaedt(t.name)) { t.zustand = Zustand::Defekt; t.grund = "crash guard cannot write"; return; }

    bool ok = false;
    std::string grund;
    if (!geschuetzt([&] { ok = t.pruefen ? t.pruefen(grund) : true; }, grund)) ok = false;
    if (kaputt == "pruefung") { ok = false; grund = "broken on purpose (developer switch)"; }
    if (!ok) { t.zustand = Zustand::Defekt; t.grund = grund.empty() ? "check failed" : grund; return; }

    if (kaputt == "absturz") {
        dateien::log(ordner_, "Teil " + t.name + ": absichtlicher Absturz (Entwicklerschalter)");
        TerminateProcess(GetCurrentProcess(), 0xDEAD);
    }
    ok = geschuetzt([&] {
        if (kaputt == "fehler") RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
        t.starten();
    }, grund);
    t.zustand = ok ? Zustand::An : Zustand::Defekt;
    t.grund = ok ? "" : grund;
}

void Verwaltung::alleStarten(const json::Wert& e, bool nurKern) {
    for (auto& t : liste_) {
        einenStarten(t, e, nurKern);
        dateien::log(ordner_, "Teil " + t.name + ": " + name(t.zustand) + (t.grund.empty() ? "" : " (" + t.grund + ")"));
    }
    statusSchreiben();
}

void Verwaltung::schalten(const std::string& n, bool an, const json::Wert& e) {
    std::lock_guard s(sperre);
    for (auto& t : liste_) {
        if (t.name != n || (t.zustand == Zustand::An) == an) continue;
        t.zustand = Zustand::Aus;
        t.grund = an ? "" : "turned off";
        if (an) { einenStarten(t, e, false); schutz_.zurueck(); }
    }
    statusSchreiben();
}
void Verwaltung::neuVersuchen(const std::string& n, const json::Wert& e) {
    std::lock_guard s(sperre);
    schutz_.entsperren(n);
    for (auto& t : liste_) {
        if (t.name != n || t.zustand != Zustand::Defekt) continue;
        t.zustand = Zustand::Aus;
        t.grund.clear();
        einenStarten(t, e, false);
        schutz_.zurueck();
        dateien::log(ordner_, "Teil " + n + " neu versucht: " + name(t.zustand) + (t.grund.empty() ? "" : " (" + t.grund + ")"));
    }
    statusSchreiben();
}
void Verwaltung::defekt(const std::string& n, const std::string& grund) {
    std::lock_guard s(sperre);
    for (auto& t : liste_) if (t.name == n) { t.zustand = Zustand::Defekt; t.grund = grund; }
    dateien::log(ordner_, "Teil " + n + " abgeschaltet: " + grund);
    statusSchreiben();
}
Zustand Verwaltung::zustand(const std::string& n) const {
    for (auto& t : liste_) if (t.name == n) return t.zustand;
    return Zustand::Aus;
}

void Verwaltung::statusSchreiben() const {
    json::Wert w = json::Wert::neuesObjekt();
    for (auto& t : liste_) {
        w[t.name]["zustand"] = json::Wert(name(t.zustand));
        w[t.name]["grund"] = json::Wert(t.grund);
    }
    dateien::jsonSchreiben(ordner_ + L"\\status.json", w);
}

json::Wert einstellungenLaden(const std::wstring& ordner) {
    const std::wstring p = ordner + L"\\einstellungen.json", sicher = p + L".sicherung";
    json::Wert w;
    if (dateien::jsonLesen(p, w)) return w;
    if (dateien::gibtEs(p)) {
        MoveFileExW(p.c_str(), (p + L".defekt").c_str(), MOVEFILE_REPLACE_EXISTING);
        dateien::log(ordner, "Einstellungen beschädigt, liegen jetzt als einstellungen.json.defekt daneben");
    }
    if (dateien::jsonLesen(sicher, w)) dateien::log(ordner, "Einstellungen aus der Sicherung geladen");
    else { w = standard(); dateien::log(ordner, "Einstellungen mit Standardwerten angelegt"); }
    dateien::jsonSchreiben(p, w);
    return w;
}

bool einstellungenSpeichern(const std::wstring& ordner, const json::Wert& w) {
    const std::wstring p = ordner + L"\\einstellungen.json";
    json::Wert alt;  // nur eine heile Fassung darf die Sicherung ersetzen
    if (dateien::jsonLesen(p, alt)) CopyFileW(p.c_str(), (p + L".sicherung").c_str(), FALSE);
    return dateien::jsonSchreiben(p, w);
}

}  // namespace teile
