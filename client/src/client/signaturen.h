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
// Weiter hinten in derselben Funktion: Minecraft fragt nach den Maßen seiner Oberfläche und setzt das Bild (16 x 16) auf abgerundet(Maß / 2 - 8)
constexpr const char* kKreuzMass = "48 8B 06 48 8B 80 ?? ?? ?? ?? 48 8D 95 ?? ?? ?? ?? 48 89 F1 FF 15 ?? ?? ?? ?? 48 8B 06 48 8B 80";
constexpr int kKreuzMassPlatz = 6;  // Stelle der Abfrage in der Tabelle des Spiels
constexpr const char* kKreuzOrt = "F2 0F 10 50 ?? 0F 59 D1 0F 5C D0 F3 0F 5B C2";
constexpr int kKreuzOrtFeld = 4;    // hier stehen Breite und Höhe (zwei Kommazahlen)
constexpr const char* kKreuzAbfrage = "56 57 53 48 83 EC 20 48 8B B9 ?? ?? ?? ?? 48 85 FF";  // Anfang der Abfrage. Sie wird nicht gerufen, nur gelesen
constexpr int kKreuzAbfrageFeld = 10;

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

// --- Stufe 3: Freelook, angesehener Block, Spielerliste, Shulkerkisten, gefunden in 1.26.71.1 ---
// Optionen::ansicht(): Option 3, 0 = eigene Augen, 1 = von hinten, 2 = von vorn
constexpr const char* kAnsicht =
    "48 8B 01 48 8B 40 08 48 8D 54 24 ?? 41 B8 03 00 00 00 FF 15 ?? ?? ?? ?? 48 8B 4C 24 ?? 48 89 C8 48 8B 49 08 "
    "48 8B 89 ?? ?? ?? ?? 48 85 C9 75 ?? 8B 40 18";
// Dreht die Figur mit der Kamera mit
constexpr const char* kFigur =
    "80 B9 88 00 00 00 00 75 08 48 89 F1 E8 ?? ?? ?? ?? 48 8D 7E 08 48 89 F9 E8 ?? ?? ?? ?? 84 C0 74 ?? 48 8B 0F E8 ?? ?? ?? ?? 48 8B 08 48 8B 01 48 8B 40 28 "
    "FF 15 ?? ?? ?? ?? 48 85 C0 74 ?? 48 89 C7 48 8D 48 08 E8 ?? ?? ?? ?? 84 C0 74 ?? 48 8D 4E 50 C6 44 24 2F 00";
// Handeln: ist die Stufe dieses Trades schon freigeschaltet? Vergleicht, dann trägt sie das Ergebnis unter dem Namen der Angabe ein.
// Direkt hinter dem Muster steht die Sprungweite zur Funktion, die einträgt. Gefunden in 1.26.71.1
constexpr const char* kHandelFrei = "44 39 F3 0F 9E 45 FF 48 8B 47 10 48 83 7F 18 10 72 03 48 8B 3F 48 89 7D E0 48 89 45 E8 48 8D 55 E0 4C 8D 45 FF 48 89 F1 E8";
// HUD: eine Funktion beantwortet alle Angaben, gesucht an der FNV-1a-Zahl von „#editor_chat_visible“ (ist der Chat zu sehen?).
// Angaben: selbst, ungenutzt, Zahl, Name, Ablage. Am Ende derselben Funktion wird ein Ja/Nein eingetragen (kHudEintrag), dort steht die Sprungweite. Gefunden in 1.26.71.1
constexpr unsigned kChatZahl = 0x01D9C3DB;
constexpr const char* kHudFrage = "41 81 F8 DB C3 D9 01 0F 84 ?? ?? ?? ??";
constexpr const char* kHudEintrag = "4C 8D 85 ?? ?? ?? ?? 48 89 F1 E8 ?? ?? ?? ?? B0 01";
constexpr int kHudEintragWeit = 0x3400, kHudEintragSprung = 11;
// In derselben Funktion: „#editor_chat_offset“, so weit ist der Chat verschoben (zwei floats in GUI-Punkten). Sprung dorthin, dort wird das Paar eingetragen
constexpr unsigned kChatOrtZahl = 0x5933E5AC;
constexpr const char* kHudOrt = "41 81 F8 AC E5 33 59 0F 84 ?? ?? ?? ??";
constexpr const char* kHudOrtEintrag = "48 89 F1 49 89 D8 E8 ?? ?? ?? ?? E9";
constexpr int kHudOrtSprung = 9, kHudOrtWeit = 0x80, kHudOrtEintragSprung = 7;
// Minecraft zeichnet seinen eigenen Rahmen: Spiel -> Level -> Treffer der Blickrichtung. Beide Stellen stehen in derselben Funktion
constexpr const char* kZielLevel = "48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 49 89 C7 48 8B 86 88 01 00 00";
constexpr const char* kZiel = "49 8B 07 48 8B 80 ?? ?? ?? ?? 4C 89 F9 FF 15 ?? ?? ?? ?? 90 48 83 C0 ?? 45 84 E4 0F 95 44 24 20";
constexpr int kZielLevelPlatz = 6, kZielPlatz = 6, kZielOrt = 23;
// Ebenda: Spiel -> Bildmaler -> Maler des Spielers -> Ort der Kamera in der Welt
constexpr const char* kMaler =
    "48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 4D 85 F6 0F 84 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 41 80 BE 99 02 00 00 00 0F 85 ?? ?? ?? ?? "
    "48 89 BD ?? ?? ?? ?? 48 89 85 ?? ?? ?? ?? 48 8B 98 ?? ?? ?? ??";
constexpr int kMalerPlatz = 6, kMalerSpieler = 65;
constexpr const char* kKamera = "4C 8D A3 ?? ?? ?? ?? F2 0F 10 86 ?? ?? ?? ?? 0F 57 05 ?? ?? ?? ?? B8 00 00 00 80 33 86";
constexpr int kKameraFeld = 11;
// Umriss eines Blocks (Funktion der Blockart) und Name der Blockart
constexpr const char* kForm = "49 8B 48 ?? 48 8B 01 48 8B 40 ?? 48 8D 95 ?? ?? ?? ?? 48 89 54 24 20 4C 89 C2 4D 89 C8 4D 89 E1 FF 15";
constexpr int kFormArt = 3, kFormPlatz = 10;
// Alle Teile eines Blocks (Treppe, Zaun ...): reicht nur an die Funktion weiter, die sie in eine Liste schreibt, daher der Platz
constexpr const char* kTeile = "48 83 EC 38 0F 28 44 24 60 48 8B 01 48 8B 40 ?? 0F 11 44 24 20 FF 15 ?? ?? ?? ?? B0 01 48 83 C4 38 C3";
constexpr int kTeilePlatz = 15;
// Zeichner der Blütenbeete (Pink Petals, Wildflowers, Leaf Litter): liest Richtung und Anzahl aus den Bits des Blocks. Die Beschreibung der Bits liegt in der Blockart
constexpr const char* kBeetRichtung = "4D 8B 40 ?? 48 8B 35 ?? ?? ?? ?? 48 89 85 ?? ?? ?? ?? 0F B7 90 ?? ?? ?? ?? 49 8B 80 ?? ?? ?? ?? 4C 8B 50 08 45 0F B6 5A 19 48 89 C7";
constexpr const char* kBeetAnzahl = "41 0F B6 F9 F3 0F 2A F7 4C 8B 0D ?? ?? ?? ?? 48 89 C1 45 84 DB 75";
constexpr int kBeetRichtungNr = 7, kBeetBits = 21, kBeetListe = 28, kBeetAnzahlNr = 11;
// Einstellung „Outline Selection“ (Option 0x13): 1 = Rahmen. Führt zu den Funktionstabellen der Einstellungen. kRahmenFrage: Minecraft fragt sie vor seinem Rahmen
constexpr const char* kRahmenWert = "41 B8 13 00 00 00 FF 15 ?? ?? ?? ?? 48 8B 44 24 30 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? 48 89 C1 48 8B 40 08 48 8B 80 38 02 00 00 48 85 C0 75 ?? B8 02 00 00 00 80 79 10 01";
constexpr const char* kRahmenFrage = "48 8B 08 48 8B 91 ?? ?? ?? ?? 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 40 84 FF 0F 84 ?? ?? ?? ?? 83 F8 01 40 0F 94 C7";
constexpr int kRahmenZurueck = 22, kRahmenFragePlatz = 6;  // hierhin kehrt die Abfrage zurück, Platz in der Tabelle
// Block Outline (weltrahmen.cpp). „Hat dieser Block einen Rahmen?“ fragt zuerst eine Einstellung, rdi = Maler der Welt
constexpr const char* kWeltFrage = "48 8B 89 ?? ?? ?? ?? 48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 48 8B 08 48 8B 91 ?? ?? ?? ?? 48 89 C1 48 89 D0 FF 15 ?? ?? ?? ?? 84 C0 0F 85 ?? ?? ?? ?? 4C 8D B7 ?? ?? ?? ?? 48 8D 4C 24 ?? 4C 89 F2 E8";
constexpr int kWeltFragePlatz = 29, kWeltFrageZurueck = 45;
// Ihr Aufrufer ruft danach die Funktion, die den Rahmen zeichnet, rdi = Zeichenkontext
constexpr const char* kWeltKontext = "4C 89 74 24 20 48 89 D9 48 89 FA 4D 89 F8 49 89 F1 E8";
constexpr int kWeltKontextSprung = 18;
// Darin: Bild im Kontext, Stift und Farbe im Bild, Ort der Kamera im Maler, ein Punkt, Material und Ausgabe
constexpr const char* kWeltBild = "48 8B 7A ?? 48 8B 05";
constexpr int kWeltBildFeld = 3;
constexpr const char* kWeltKamera = "48 8B 9F ?? ?? ?? ?? 4C 8D A3 ?? ?? ?? ?? F2 0F 10 86 ?? ?? ?? ?? 0F 57 05";
constexpr int kWeltStift = 3, kWeltVersatz = 10, kWeltKameraFeld = 18;
constexpr const char* kWeltPunkt = "F3 0F 10 8D ?? ?? ?? ?? 48 89 D9 E8";
constexpr int kWeltPunktSprung = 12;
constexpr const char* kWeltAus = "48 8B 47 ?? 0F 10 05 ?? ?? ?? ?? 0F 11 00 C6 40 10 01 C6 85 ?? ?? ?? ?? 00 48 81 C6 ?? ?? ?? ?? 4C 8D 8D ?? ?? ?? ?? 48 89 F9 48 89 DA 49 89 F0 E8";
constexpr int kWeltFarbe = 3, kWeltMaterial = 28, kWeltAusSprung = 49;
constexpr const char* kWeltBeginn = "56 57 55 53 48 83 EC 38 48 8B 05 ?? ?? ?? ?? 48 31 E0 48 89 44 24 30 80 B9 ?? ?? ?? ?? 00 0F 85 ?? ?? ?? ?? 48 89 CE 80 B9 ?? ?? ?? ?? 00 0F 85 ?? ?? ?? ?? 44 89 CF 44 89 C3 0F B6 AC 24 80 00 00 00";
constexpr const char* kBlockName = "48 8B 43 ?? 48 8D B0 ?? ?? ?? ?? 0F B6 88 ?? ?? ?? ?? 85 C9 4C 8D 8D";
constexpr int kBlockNameFeld = 7;
// Spieler -> Level -> Liste aller Spieler. Kommt mehrmals vor, alle Treffer müssen dasselbe ergeben
constexpr const char* kListe = "48 8B 8E ?? ?? ?? ?? 48 8B 01 48 8B 80 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 4C 8B 70 08 4D 8B 3E EB";
constexpr int kListeLevel = 3, kListePlatz = 13;
// Text eines Items: Name, Verzauberungen … Direkt hinter dem Muster die Sprungweite zur Funktion, die eine Zeile anhängt. Platz in der Tabelle jeder Item-Art
constexpr const char* kItemText = "48 83 7D C0 00 74 0D 48 8D 55 B0 48 89 F1 E8";
constexpr int kItemTextPlatz = 53;
// Hinweistext der Shulkerkiste: zählt auf, was darin ist
constexpr const char* kKisteText = "4C 89 CE 48 89 D7 0F B6 45 70 88 44 24 20 E8 ?? ?? ?? ?? 48 8B 57 ?? 48 8D 7D B8 48 89 F9 E8";
constexpr int kKisteZusatz = 22;
constexpr const char* kTagArt = "4C 8B 24 C8 49 8B 04 24 48 8B 40 ?? 4C 89 E1 FF 15 ?? ?? ?? ?? 90 3C 0A 75";
constexpr int kTagArtPlatz = 11;
// Zusatzdaten lesen: Zahl (Byte), Text und Liste nach ihrem Namen
constexpr const char* kTagByte = "48 8D 4B 40 31 C0 80 7B 68 01 48 0F 44 C1";
constexpr const char* kTagText = "48 8D 4B 40 31 C0 80 7B 68 08 48 0F 44 C1";
constexpr const char* kTagListe = "48 8D 4B 40 31 C0 80 7B 68 09 48 0F 44 C1";
// Hinweistext neben dem Mauszeiger, läuft in jedem Bild
constexpr const char* kHinweis = "49 8B 41 40 80 B8 80 04 00 00 00 74 07 31 C0 E9 ?? ?? ?? ?? 48 89 CE 4C 89 C1 4C 89 C3 48 89 D7 4D 89 CF E8";
constexpr const char* kHinweisText = "4C 8D 7E ?? 4C 8B 46 ?? 48 8B 7E ?? 4D 89 FC 48 83 FF 10 72";
// --- Freecam, gefunden in 1.26.71.1. kSichtfeld steht auf Platz 6 einer Tabelle: alles, was die Kamera beim Spiel erfragt ---
// Platz 2: Ort der Figur, an der die Kamera hängt (zwischen zwei Takten gerechnet). Platz 14: Strahl von A nach B, liefert den ersten Block
constexpr int kTabelleSicht = 6, kTabelleOrt = 2, kTabelleStrahl = 14;
constexpr const char* kOrtAnfang = "0F 28 F3 48 89 D6 C6 42 0C 00";
constexpr const char* kOrtEnde = "F3 0F 10 45 D8 F2 0F 10 4D D0 F2 0F 11 0E F3 0F 11 46 08 80 7E 0C 00 75 04 C6 46 0C 01";
constexpr const char* kStrahlAnfang = "4C 89 CB 4C 89 C7 48 89 D6 48 8B 49 08 48 8B 01 48 8B 40 60 FF 15";
constexpr const char* kStrahlEnde = "8B 84 24 BC 00 00 00 89 46 08 48 8B 84 24 B4 00 00 00 48 89 06 C6 46 0C 01";
// Steht man in einem Realm? Minecrafts eigene Abfrage (Platz 102 im Hauptobjekt des Spiels) wird nicht gerufen, nur gefunden: daraus die Abstände.
// Hauptobjekt -> Verwaltung der Mitspieler -> „nicht verbunden“ (Byte), Stand -> Zahl, 0 = kein Realm
constexpr const char* kRealm = "56 57 48 83 EC 28 48 8B 81 ?? ?? ?? ?? 48 85 C0 74 09 80 B8 ?? ?? ?? ?? 00 74 04 31 C0 EB 2B 48 8B 70 ?? 48 89 F1 E8 ?? ?? ?? ?? 85 C0 75 22 81 7E 4C FF FF FF 7F 74 23 83 7E ?? 00 40 0F 95 C7";
constexpr int kRealmVerwaltung = 9, kRealmWeg = 20, kRealmStand = 34, kRealmZahl = 58, kRealmPlatz = 102;
// --- Hitboxes und Food, gefunden in 1.26.71.1. Alles steht in der Ablage der Bestandteile, die Muster belegen nur den Aufbau ---
// Kasten eines Wesens: 32 Byte, darin kleinste und größte Ecke
constexpr const char* kKasten =
    "BA CF B3 C1 BA E8 ?? ?? ?? ?? 48 89 C3 44 89 F0 25 FF FF 03 00 89 C1 C1 E9 0B 48 8B 53 08 4C 8B 43 10 49 29 D0 49 C1 F8 03 4C 39 C1 73 ?? 48 8B 0C CA 48 85 C9 74 ?? "
    "25 FF 07 00 00 44 89 F2 81 E2 00 00 FC FF 8B 04 81 31 C2 81 FA FE FF 03 00 77 ?? 89 C1 81 E1 80 FF 03 00 48 8B 53 50 C1 E9 04 83 E0 7F C1 E0 05 48 03 04 0A";
// Merkmale eines Wesens: 24 Byte, je Merkmal ein Bit
constexpr const char* kMerkmale =
    "BA F3 26 74 C6 E8 ?? ?? ?? ?? 44 89 F1 81 E1 FF FF 03 00 89 CA C1 EA 0B 4C 8B 40 08 4C 8B 48 10 4D 29 C1 49 C1 F9 03 4C 39 CA 73 ?? 49 8B 14 D0 48 85 D2 74 ?? "
    "81 E1 FF 07 00 00 45 89 F0 41 81 E0 00 00 FC FF 8B 0C 8A 41 31 C8 41 81 F8 FE FF 03 00 77 ?? 89 CA 81 E2 80 FF 03 00 4C 8B 40 50 C1 EA 04 83 E1 7F 48 8D 04 49 C1 E0 03 49 03 04 10";
// Art eines Wesens: eine Zahl, 0x13F = Spieler
constexpr const char* kWesenArt = "41 83 E0 7F 42 81 3C 80 3F 01 00 00";
// Werte des Spielers (Hunger, Sättigung ...): Liste ab +0x18, je 0x88 Byte. Der jetzige Wert steht am Ende eines Eintrags
constexpr const char* kWerte = "4D 89 C1 49 C1 E1 05 4F 8D 04 41 4C 03 41 18";
constexpr const char* kWertJetzt = "C7 43 78 00 00 A0 41 66 0F 6F 05 ?? ?? ?? ?? F3 0F 7F 43 68 F3 0F 10 4B ?? 48 89 D9";
constexpr int kWertFeld = 24;
// Spielart des Spielers: 5 heißt „Standard der Welt“, dann fragt Minecraft das Level
constexpr const char* kWeltArt = "83 F8 05 75 1C 48 8B 89 ?? ?? 00 00 48 8B 01 48 8B 80 ?? ?? 00 00 48 8B 15";
constexpr int kWeltArtLevel = 8, kWeltArtPlatz = 18;
// Rolle eines Spielers (Visitor, Member, Operator, Custom): zweites Byte seiner Rechte. Die Zahl im Muster ist deren Größe
constexpr const char* kRolle = "81 E2 FF FF 03 00 83 E2 7F 48 69 CA ?? ?? ?? ?? 0F B6 44 08 01 48 83 C4 28 C3";
constexpr int kRolleGroesse = 12;
constexpr int kHinweisFeld = 3, kHinweisLaenge = 7, kHinweisPlatz = 11;

}  // namespace signaturen
