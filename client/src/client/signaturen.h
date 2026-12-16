// Alle Suchmuster für Stellen im Spiel. Nirgends sonst stehen welche, feste Adressen gibt es nicht.
// ?? = beliebiges Byte (Sprungweiten und Adressen, die sich mit jedem Update ändern).
// Nach einem Update: spielpruefung.exe <Minecraft.Windows.exe> zeigt, was noch gefunden wird.
#pragma once
namespace signaturen {

// Optionen::helligkeit(): holt Option 0x32 (gfx_gamma) und liest ihren Wert. Gefunden in 1.26.71.1
constexpr const char* kHelligkeit =
    "48 8B 01 48 8B 40 08 48 8D 54 24 ?? 41 B8 32 00 00 00 FF 15 ?? ?? ?? ?? 48 8B 4C 24 ?? 48 89 C8 48 8B 49 08 "
    "48 8B 89 ?? ?? ?? ?? 48 85 C9 75 ?? F3 0F 10 40 18";

// Kamera::sichtfeld(): Ende der Funktion, rechnet Grad in Bogenmaß um und schreibt Wert + "vorhanden". Gefunden in 1.26.71.1
constexpr const char* kSichtfeld =
    "F3 0F 5D C1 F3 0F 59 C6 F3 0F 59 05 ?? ?? ?? ?? F3 0F 11 06 B0 01 88 46 04";
constexpr int kSichtfeldGrad = 12;  // hier steht die Adresse der Zahl pi/180, zur Kontrolle

// Fadenkreuz zeichnen: fragt am Anfang dreimal beim Spiel nach, ob es versteckt sein soll. Zeichnet nur das Fadenkreuz. Gefunden in 1.26.71.1
constexpr const char* kKreuz =
    "48 8B 06 48 8B 80 ?? ?? ?? ?? 48 89 F1 FF 15 ?? ?? ?? ?? 84 C0 75 ?? 48 8B 06 48 8B 80 ?? ?? ?? ?? 48 89 F1 FF 15 ?? ?? ?? ?? "
    "48 8B 08 48 8B 91 ?? ?? ?? ?? 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 84 C0 75 ?? 48 8B 06 48 8B 80 ?? ?? ?? ?? 48 89 F1 FF 15 ?? ?? ?? ?? 84 C0 74";
constexpr const char* kKreuzLaden = "0F 10 05";  // erste Stelle dahinter lädt den Namen des Bildes, zur Kontrolle
constexpr const char* kKreuzBild = "textures/ui/cross_hair";

// --- Koordinaten: alle Stellen in 1.26.71.1 gefunden. Zahlen dahinter = Stelle im Muster, an der der gesuchte Wert steht ---
// Anfang von Kamera::sichtfeld(): Zeiger auf das Spiel (Client)
constexpr const char* kKlient = "48 8B 49 ?? 48 8B 01";
constexpr int kKlientFeld = 3;
// Renderer holt den Spieler (Tabellenplatz) und liest seine Blickrichtung
constexpr const char* kSpieler =
    "48 8B 8E ?? ?? ?? ?? 48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 80 B8 ?? ?? ?? ?? 00 "
    "0F 85 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? F3 0F 10 05 ?? ?? ?? ?? F3 0F 10 49 04";
constexpr int kSpielerPlatz = 13, kSpielerDrehung = 48;
// Spieler: Ort und Körper (Quader, in dem er steht)
constexpr const char* kKoerper = "48 8B 86 ?? ?? ?? ?? 48 8B 8E ?? ?? ?? ?? F3 0F 10 79 1C 0F 57 C0 F3 0F 10 70 08";
constexpr int kKoerperFeld = 10;
// Spieler -> Dimension -> Blöcke -> Biom an einer Stelle. Kommt mehrmals vor, alle Treffer müssen dasselbe ergeben
constexpr const char* kWelt =
    "48 8B 9E ?? ?? ?? ?? 48 8B B6 ?? ?? ?? ?? 48 85 F6 74 2B F0 FF 4E 08 75 25 48 8B 06 48 8B 00 48 89 F1 FF 15 ?? ?? ?? ?? "
    "F0 FF 4E 0C 75 10 48 8B 06 48 8B 40 08 48 89 F1 FF 15 ?? ?? ?? ?? 48 8B 03 48 8B 40 ?? 48 89 D9 FF 15 ?? ?? ?? ?? "
    "48 89 C6 4C 8D 44 24 20 48 89 F9 48 89 C2 E8 ?? ?? ?? ?? 84 C0 74 ?? 48 8D 7C 24 20 48 89 F1 48 89 FA E8 ?? ?? ?? ??";
constexpr int kWeltDimension = 3, kWeltPlatz = 68, kWeltBiom = 113;
// Erzeugen eines Bioms: hier wird der Name abgelegt
constexpr const char* kBiomName = "48 81 C1 ?? ?? ?? ?? 41 0F 10 00 0F 29 45 ?? 48 8D 55 ?? 48 89 4D ?? E8";
constexpr int kBiomNameFeld = 3;

// --- Items, Effekte, Weltname, Karte (welt.cpp), gefunden in 1.26.71.1 ---
// Angezogene Rüstung holen. So lang, weil welt.cpp die Ablage der Spieler-Bestandteile selbst liest und alle Abstände hier geprüft werden
constexpr const char* kRuestung =
    "48 8B 51 08 8B 41 10 48 8B 4A 48 4C 8B 42 50 49 29 C8 49 C1 E8 03 41 FF C8 41 81 E0 A9 41 61 B0 4E 8D 0C C1 48 8B 4A 68 0F 1F 40 00 "
    "4D 8B 01 49 83 F8 FF 0F 84 ?? ?? ?? ?? 49 C1 E0 05 4E 8D 0C 01 42 81 7C 01 08 A9 41 61 B0 75 ?? 4C 01 C1 48 39 4A 70 74 ?? 48 8B 49 10 "
    "48 85 C9 74 ?? 89 C2 81 E2 FF FF 03 00 41 89 D0 41 C1 E8 0B 4C 8B 49 08 4C 8B 51 10 4D 29 CA 49 C1 FA 03 4D 39 D0 73 ?? 4F 8B 04 C1 4D 85 C0 74 ?? "
    "81 E2 FF 07 00 00 25 00 00 FC FF 41 8B 14 90 31 D0 3D FE FF 03 00 77 ?? 48 8B 41 50 89 D1 C1 E9 04 81 E1 F8 3F 00 00 48 8B 04 08 48 85 C0 74 ?? "
    "81 E2 FF FF 03 00 83 E2 7F C1 E2 04 48 8B 44 10 08";
// Schaden eines Items: sucht „Damage“ in seinen Zusatzdaten. Davor in derselben Funktion: Fach aus einem Behälter holen
constexpr const char* kSchaden = "48 89 F9 E8 ?? ?? ?? ?? 48 85 C0 74 0B 0F BF 40 08 0F 57 F6 F3 0F 2A F0";
constexpr int kSchadenFunktion = 4;
constexpr const char* kFach = "48 8B 08 4C 8B 41 ?? 48 89 C1 89 FA 4C 89 C0 FF 15";
constexpr int kFachPlatz = 6;
// Höchste Haltbarkeit (Funktion des Items, gilt auch für normale Items; die Abfrage „query.max_durability“ kennt nur Add-on-Items), Name und Item in der Hand, Inventar
constexpr const char* kHaltbarkeit = "48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 66 85 C0 0F 8E ?? ?? ?? ?? 48 8B 4E 10 48 85 C9 74 ?? 48 8D 05";
constexpr int kHaltbarkeitPlatz = 6;
constexpr const char* kItemName = "48 8B 81 ?? ?? ?? ?? 48 85 C0 74 08 48 05 90 00 00 00 EB 0A 48 81 C1 ?? ?? ?? ?? 48 89 C8";
constexpr int kItemNameFeld = 23;
constexpr const char* kHand = "48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? EB 5E";
constexpr int kHandPlatz = 6;
constexpr const char* kInventar = "48 8B 89 ?? ?? ?? ?? 48 8B 89 ?? ?? ?? ?? 48 8B 11 4C 8B 82 98 01 00 00 48 89 C2 4C 89 C0 FF 15";
constexpr int kInventarFeld = 3, kInventarBehaelter = 10;
// Effekte: Liste durchsuchen (Größe eines Eintrags) und Eintrag füllen (Restzeit +4, Stärke +0x20)
constexpr const char* kEffekte = "48 8D 0C 52 48 8B 14 C8 48 8B 4C C8 08 48 39 CA 74 ?? 44 8B 05 ?? ?? ?? ?? 48 81 C2 A8 00 00 00";
constexpr const char* kEffektFelder = "41 89 40 04 45 89 70 08 41 C6 40 0C 01 41 89 58 10 41 C6 40 14 01 45 89 60 18 41 C6 40 1C 01 8B 85 ?? ?? ?? ?? 41 89 40 20";
// Spieler -> Level -> Weltdaten -> Name der Welt
constexpr const char* kWeltName = "48 8B B8 ?? ?? ?? ?? 48 8B 07 48 8B 80 ?? ?? ?? ?? 48 89 F9 FF 15 ?? ?? ?? ?? 4C 8D 88 ?? ?? 00 00 48 8D 9E ?? ?? ?? ?? 4C 39 CB";
constexpr int kWeltNameLevel = 3, kWeltNamePlatz = 13, kWeltNameFeld = 29;
// Höchste und tiefste Stelle der Dimension
constexpr const char* kGrenzen = "8B 4C 24 24 0F BF 50 ?? 39 D1 0F 8D ?? ?? ?? ?? 0F BF 50 ?? 39 D1 0F 8C";
constexpr int kGrenzenOben = 7, kGrenzenUnten = 19;
// Stück der Welt (16 x 16) an einer Stelle und seine Höhen
constexpr const char* kStueck =
    "48 8B 07 48 8B 80 ?? ?? ?? ?? 48 8D 54 24 ?? 48 89 F9 FF 15 ?? ?? ?? ?? 48 85 C0 74 29 8B 4C 24 ?? 8B 54 24 ?? 83 E1 0F 83 E2 0F C1 E2 05 48 01 C2 "
    "48 8B 40 ?? 0F B7 80 ?? ?? ?? ?? 66 03 84 4A";
constexpr int kStueckPlatz = 6, kStueckDimension = 52, kStueckTief = 56, kStueckHoehen = 64;
constexpr const char* kGeladen = "48 8B 85 ?? ?? ?? ?? 48 85 C0 74 28 0F B6 80 ?? ?? ?? ?? 3C ??";
constexpr int kGeladenFeld = 15, kGeladenStufe = 20;
// Farbe eines Blocks, wie Minecraft sie auf seine eigenen Karten malt: erst eine feste Farbe (mal Biom-Ton), sonst vom Block selbst
constexpr const char* kFarbe =
    "48 8B 01 48 8B 40 ?? 48 8D 95 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 90 48 89 C6 48 89 C1 E8 ?? ?? ?? ?? 90 48 89 C3 48 85 C0 74 7B 0F B6 4B ?? E8 ?? ?? ?? ?? 90 "
    "48 8B 08 4C 8B 51 ??";
constexpr const char* kFarbeSelbst = "48 8B 4E ?? 48 8B 01 48 8B 80 ?? ?? ?? ?? 4C 8B 15 ?? ?? ?? ?? 48 89 74 24 20 48 8D 95 ?? ?? ?? ?? 4C 8B 85 ?? ?? ?? ?? 4C 8D 8D";
constexpr int kFarbeBlock = 6, kFarbeFest = 28, kFarbeTonFeld = 44, kFarbeTon = 46, kFarbeTonPlatz = 57, kFarbeArt = 3, kFarbeSelbstPlatz = 10;

}  // namespace signaturen
