// Liest, was der Spieler dabeihat, welche Effekte wirken, wo er hinsieht und wie die Oberfläche um ihn herum aussieht.
// Nur lesen, auf dem Faden des Spiels (im Haken der Kamera). Jede Gruppe fällt für sich aus, ohne die anderen mitzunehmen.
#pragma once
#include <cstdint>
#include <array>
#include <string>
#include <vector>

namespace spiel { struct Wege; }

namespace welt {

enum Gruppe { Items, Effekte, Sicht, Karte, Ziel, Liste, Wesen, Werte, Leben, Rolle, Name, kGruppen };

struct Ding { std::string name; int anzahl = 0, schaden = 0, hoechstens = 0; };  // hoechstens 0 = geht nicht kaputt
struct Habe { Ding ruestung[4], hand; std::vector<Ding> inventar; unsigned long long belegt = 0; };  // Kopf, Brust, Beine, Füße. belegt: Bit je Platz, 0 bis 8 Hotbar, dann das Inventar von oben
struct Effekt { int id = 0, dauer = 0, stufe = 0; };                              // dauer in Zwanzigstelsekunden, < 0 = ohne Ende
// Auge des Spielers, Blick in Grad (Drehung 0 = Süden, Neigung nach unten positiv), Sichtfeld senkrecht in Bogenmaß
struct Blick { float x = 0, y = 0, z = 0, drehung = 0, neigung = 0, sichtfeld = 1; int dimension = 0; std::string welt;
    float kamera[3]{};                            // Ort der Kamera, stimmt auch beim Blick von außen
    int oben = 0, unten = 0;
    int realm = -1; };                            // 1 = Realm, 0 = nein, -1 = nicht erkennbar                   // Grenzen der Dimension
// Block, auf den man zeigt: Ort, Seite (0 unten, 1 oben, 2 Norden, 3 Süden, 4 Westen, 5 Osten), Umriss in der Welt (kleinste, größte Ecke)
struct Zielblock { int ort[3]{}, seite = 0; float umriss[6]{}; std::string name;
    std::vector<std::array<float, 6>> teile;      // woraus der Block besteht, z. B. bei Treppen zwei, sonst nur der Umriss
};

// Ein Wesen in der Nähe, das man gerade auch sieht (nicht hinter Blöcken, nicht unsichtbar)
enum class Sorte : unsigned char { Item, Geschoss, Erfahrung, Rest };  // was kein Mob und kein Spieler ist
struct Kasten { Sorte sorte = Sorte::Rest; float ecken[6]{}; bool trifft = false, eigen = false, lebt = false, mensch = false; float weit = 0, leben = -1, hoechstens = 0;
    unsigned id = 0; std::string art; long long nr = 0;  // art = Kennung wie „zombie“, nr = eindeutige Nummer. Beides nur beim getroffenen Wesen
    bool verdeckt = false;                        // steht hinter Blöcken, kommt nur auf ausdrückliche Nachfrage
    bool mitBlick = false; float gier = 0, neigung = 0;  // wohin das Wesen schaut, in Grad
    bool nameFrei = true; };                      // nur beim Spieler selbst: steht kein Block vor dem Namen über dem Kopf?
  // lebt = Mob oder Spieler, leben < 0 = unbekannt
struct Mitspieler { std::string name; int rolle = -1; bool selbst = false; long long nr = 0; };  // rolle: 0 Visitor, 1 Member, 2 Operator, 3 Custom, -1 = noch nie in der Nähe gewesen
//  // trifft = Minecraft würde es beim Klicken jetzt treffen, eigen = der Spieler selbst
struct Nahrung { float hunger = 0, saettigung = 0; int art = 0; };  // art = Spielmodus: 1 Kreativ, 6 Zuschauer

void suchen(const unsigned char* basis, bool dimensionDa);  // Muster suchen, von spiel::suchen gerufen
void realmStelle(const std::vector<void**>& plaetze);      // Plätze der Abfrage „Realm?“ in den Funktionstabellen, leer = nicht gefunden
const std::string& fehler(Gruppe g);              // leer = alles gefunden
void an(Gruppe g, bool an);                       // nur was an ist, wird gelesen
void abtasten(void* kamera, const spiel::Wege& w, float sichtfeld);  // im Haken, jedes Bild

// false = gerade in keiner Welt. Werfen, wenn das Lesen fehlschlägt
bool habe(Habe& aus);
bool haltbarkeit(const void* stapel, int& schaden, int& hoechstens);  // eines Stapels des Spiels, false = Lesen fehlgeschlagen
bool effekte(std::vector<Effekt>& aus);
bool blick(Blick& aus);
bool ziel(Zielblock& aus);                        // false = man zeigt auf keinen Block
bool spieler(std::vector<Mitspieler>& aus);       // alle Spieler der Welt
void kaestenWerte(int weite, bool alle, bool eigene);  // alle = auch Gegenstände, Pfeile, Boote. eigene = auch der Spieler selbst
bool kaesten(std::vector<Kasten>& aus, bool auchVerdeckte = false);
void erwarte(Gruppe g);                           // wirft, wenn das Lesen dieser Gruppe fehlgeschlagen ist
bool nahrung(Nahrung& aus);
constexpr int kKarte = 256;                       // Kantenlänge des Bildes, ein Punkt je Block
// Bild der Oberfläche um x, z (Mitte = Punkt 128, 128), Norden oben. false = noch nichts gelesen oder Dimension mit Decke
bool karte(int x, int z, std::uint32_t* aus);
// Karte auf Höhe des Spielers statt Oberfläche: ab Kopfhöhe nach unten, Blöcke auf Kopfhöhe dunkel. Gilt 500 ms, danach wieder Oberfläche
// Im Freien zeigt sie ohne Versatz die ganze Oberfläche, Laub zählt nicht als Dach. false = gerade Oberfläche
bool ebene(int versatz);
void ebeneFest(int y);                            // dasselbe für die Weltkarte: feste Höhe, größerer Umkreis
void ebeneBild(int x, int z, int n, int b, int h, std::uint32_t* aus);  // legt die gelesene Höhe über das Bild der Weltkarte, gleicher Ausschnitt wie weltkarte::bild
bool hoeheEbene(int x, int z, int& y);
int ebeneHoehe();                                 // Höhe der Füße, die gerade gezeigt wird
bool hoehe(int x, int z, int& y);  // Oberfläche, nur in der Nähe bekannt
std::string diagnose();
std::string stellen(Gruppe g);                    // gefundene Abstände, für spielpruefung

}  // namespace welt
