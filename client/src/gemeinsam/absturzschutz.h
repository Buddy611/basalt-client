// Absturzschutz: merkt sich vor jedem Start, was gerade lädt.
// zustand.json  = Phase, Teil, Abstürze in Folge, gesperrte Teile
// beendet.txt   = wird beim normalen Beenden angelegt
#pragma once
#include "dateien.h"

namespace schutz {

enum class Stufe { Alles, NurKern, OhneClient };

inline const char* name(Stufe s) {
    return s == Stufe::Alles ? "alles" : s == Stufe::NurKern ? "nur-kern" : "ohne-client";
}

class Absturzschutz {
public:
    explicit Absturzschutz(std::wstring ordner)
        : ordner_(std::move(ordner)), datei_(ordner_ + L"\\zustand.json"), ende_(ordner_ + L"\\beendet.txt") {
        if (!dateien::jsonLesen(datei_, z_)) z_ = json::Wert::neuesObjekt();
    }

    // Ganz am Anfang, nur im Lader. Bewertet den letzten Lauf und legt fest, wie viel geladen wird.
    Stufe beginnen(const std::string& kennung) {
        const std::string phase = z_.text("phase"), teil = z_.text("teil");
        const bool sauber = dateien::gibtEs(ende_);
        DeleteFileW(ende_.c_str());

        const bool abgestuerzt = phase == "abgestuerzt" || (!sauber && (phase == "laedt" || phase == "laeuft"));
        int n = z_.zahl("abstuerze");
        if (abgestuerzt) {
            ++n;
            if (!teil.empty()) z_["gesperrt"][teil] = json::Wert("locked after a crash while loading");
            meldung = "Letzter Lauf ist abgestürzt (" + std::to_string(n) + " in Folge" + (teil.empty() ? "" : ", beim Laden von: " + teil) + ")";
        }
        if (z_.text("kennung") != kennung) {  // neues Minecraft oder neuer Client: alles einmal neu prüfen
            if (!z_.text("kennung").empty()) meldung += (meldung.empty() ? "" : "; ") + std::string("neue Version erkannt, gesperrte Teile werden neu geprüft");
            n = 0;
            z_["gesperrt"] = json::Wert::neuesObjekt();
        }
        const Stufe s = n >= 3 ? Stufe::OhneClient : n == 2 ? Stufe::NurKern : Stufe::Alles;
        z_["kennung"] = json::Wert(kennung);
        z_["abstuerze"] = json::Wert(n);
        phaseSetzen(s == Stufe::OhneClient ? "ohne-client" : "laedt", "");
        return s;
    }

    bool teilLaedt(const std::string& t) { return phaseSetzen("laedt", t); }
    bool laeuft() { ruhe_ = "laeuft"; return zurueck(); }
    bool stabil() { z_["abstuerze"] = json::Wert(0); ruhe_ = "stabil"; return zurueck(); }
    bool zurueck() { return phaseSetzen(ruhe_, ""); }  // nach dem Start eines einzelnen Teils
    void entsperren(const std::string& t) { z_["gesperrt"].objekt.erase(t); zurueck(); }
    bool aus() { return phaseSetzen("aus", ""); }
    bool abgestuerzt() { return phaseSetzen("abgestuerzt", ""); }

    std::string gesperrt(const std::string& t) const {
        auto* g = z_.finde("gesperrt");
        return g ? g->text(t) : "";
    }
    const std::wstring& endeDatei() const { return ende_; }
    std::string meldung;

private:
    bool phaseSetzen(const char* p, const std::string& teil) {
        z_["phase"] = json::Wert(p);
        z_["teil"] = json::Wert(teil);
        return dateien::jsonSchreiben(datei_, z_);
    }
    const char* ruhe_ = "laeuft";
    std::wstring ordner_, datei_, ende_;
    json::Wert z_;
};

}  // namespace schutz
