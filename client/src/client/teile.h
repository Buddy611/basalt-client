// Jedes Menü und Modul ist ein eigenes Teil: an, aus oder defekt. Kein Teil reißt ein anderes mit.
#pragma once
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include "../gemeinsam/absturzschutz.h"

namespace teile {

enum class Zustand { Aus, An, Defekt };
inline const char* name(Zustand z) { return z == Zustand::An ? "an" : z == Zustand::Aus ? "aus" : "defekt"; }

struct Teil {
    std::string name;
    bool kern = false;                          // lädt auch nach zwei Abstürzen
    std::function<bool(std::string&)> pruefen;  // ist alles Nötige da? sonst Grund eintragen
    std::function<void()> starten;
    Zustand zustand = Zustand::Aus;
    std::string grund;
    std::string anzeige;                        // Name auf der Status-Seite
};

class Verwaltung {
public:
    Verwaltung(std::wstring ordner, schutz::Absturzschutz& s) : ordner_(std::move(ordner)), schutz_(s) {}
    void hinzu(Teil t) { liste_.push_back(std::move(t)); }
    void alleStarten(const json::Wert& einstellungen, bool nurKern);
    const std::vector<Teil>& liste() const { return liste_; }
    // Im laufenden Spiel (Menü). Alle drei schreiben status.json neu.
    void schalten(const std::string& name, bool an, const json::Wert& einstellungen);
    void neuVersuchen(const std::string& name, const json::Wert& einstellungen);
    void defekt(const std::string& name, const std::string& grund);
    Zustand zustand(const std::string& name) const;
    std::recursive_mutex sperre;

private:
    void einenStarten(Teil& t, const json::Wert& einstellungen, bool nurKern);
    void statusSchreiben() const;
    std::wstring ordner_;
    schutz::Absturzschutz& schutz_;
    std::vector<Teil> liste_;
};

// Führt etwas aus und fängt C++-Fehler und Zugriffsfehler ab. false = Fehler, Grund steht in grund.
bool geschuetzt(const std::function<void()>& f, std::string& grund);
// Entwicklerschalter aus einstellungen.json für ein Teil, sonst leer
std::string kaputtSchalter(const json::Wert& einstellungen, const std::string& name);

// Einstellungen: bei Schaden die Sicherung, sonst Standardwerte
json::Wert einstellungenLaden(const std::wstring& ordner);
bool einstellungenSpeichern(const std::wstring& ordner, const json::Wert& w);

}  // namespace teile
