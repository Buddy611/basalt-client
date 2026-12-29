#!/bin/bash
# Chunk Borders, Hitboxes, Disable VSync, Food im Ersatzprogramm: Bilder, Tasten F3+G und F3+B, Ausfälle
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/neun"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"
python -c "
b=b''.join(bytes((120,160,210,255) if y<540 else (70,110,60,255))*1920 for y in range(1080)); open('testdaten/land.rgba','wb').write(b)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; python - "$1" "$2" > "$D/einstellungen.json" <<'P'
import json,sys
e={"teile":{n:{"an":False} for n in ("fps","cps","keystrokes","coordinates")}}; e["teile"]|={n:{"an":True} for n in sys.argv[1].split(",") if n}; e|=json.loads(sys.argv[2] or "{}"); print(json.dumps(e))
P
}
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
soll() { if grep -q "$2" "$D/$1"; then echo "   ok: $2"; else echo "   FEHLT in $1: $2"; F=1; fi; }
nicht() { if grep -q "$2" "$D/$1"; then echo "   FEHLER in $1: $2"; F=1; else echo "   ok: kein $2"; fi; }
png() { python -c "
from PIL import Image
import sys
for n in sys.argv[1:]: Image.open('testdaten/%s.ppm'%n).save('testdaten/%s.png'%n)" "$@"; }
# Anteil der Punkte in dieser Farbe im Bild: farbe <bild> <RRGGBB> <ja|nein> <Text>
farbe() { python - "$@" <<'P' || F=1
from PIL import Image
import sys
b,f,w,t=sys.argv[1:]; z=tuple(int(f[i:i+2],16) for i in (0,2,4)); n=sum(c for c,p in Image.open(f"testdaten/{b}.ppm").convert("RGB").crop((0,0,1400,1080)).getcolors(1<<24) if max(abs(x-y) for x,y in zip(p,z))<4)
ok=(n>30)==(w=="ja"); print("   %s: %s (%d Punkte)"%("ok" if ok else "FEHLER",t,n)); raise SystemExit(not ok)
P
}
O='ort 5.5 90 10.5 200 plains'
echo "== Chunk Borders"; neu chunks
lauf "warte 4500\nspielt 1\n$O\nlaufe 500\nbild testdaten/n1.ppm\nneigung 60\nlaufe 300\nbild testdaten/n2.ppm"; farbe n1 FFD84A ja "gelbe Linien"; nicht log.txt abgeschaltet
echo "== Hitboxes: sichtbar, Treffer, unsichtbar, hinter Blöcken, im Boden"
W='weltname Meine_[Hitboxes] 320 -64'; Z='wesen 6.5 90 7.5 0.6 1.95 256 3 90 4 0.9 1.4 256 9 90 5 0.3 0.3 64'
neu hitboxes; lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nlaufe 500\nbild testdaten/n3.ppm\nschlagbar 1\nlaufe 300\nbild testdaten/n4.ppm\nschlagbar 0\nwesen 6.5 90 7.5 0.6 1.95 -256\nlaufe 1500\nbild testdaten/n5.ppm\nwesen 6.5 60 7.5 0.6 1.95 256\nlaufe 300\nbild testdaten/n6.ppm"
farbe n3 FFFFFF ja "weiße Kästen"; farbe n3 EF4444 nein "nichts rot ohne Treffer"; farbe n4 EF4444 ja "getroffenes Wesen rot"; farbe n4 FFFFFF ja "die anderen bleiben weiß"; farbe n5 FFFFFF nein "Unsichtbare ohne Kasten"; farbe n6 FFFFFF nein "im Boden ohne Kasten"
nicht log.txt abgeschaltet; soll log.txt "Hitboxes erlaubt"
echo "== Hitboxes: andere Dimension, entfernt, die eigene nur von hinten"; neu hitboxes
lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nlaufe 500\nfremd\nlaufe 300\nbild testdaten/q1.ppm\nentfernt\nlaufe 300\nbild testdaten/q2.ppm\nansicht 1 4\nansichtsoll 1\nlaufe 500\nbild testdaten/q3.ppm"; png q1 q2 q3
farbe q1 FFFFFF nein "andere Dimension ohne Kasten"; farbe q2 FFFFFF nein "entfernte Wesen ohne Kasten"; farbe q3 FFFFFF ja "eigener Kasten von hinten"; nicht log.txt abgeschaltet
neu '' '{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"hitboxes":{"an":true,"eigene":false}}}'; lauf "warte 4500\nspielt 1\n$W\n$O\nansicht 1 4\nansichtsoll 1\nlaufe 500\nbild testdaten/q4.ppm"; farbe q4 FFFFFF nein "eigener Kasten ausgeschaltet"
neu hitboxes; lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nansicht 2 -4\nansichtsoll 2\nlaufe 500\nbild testdaten/q5.ppm"; farbe q5 FFFFFF ja "auch in der Ansicht von vorn"
echo "== Hitboxes auf fremdem Server"; neu hitboxes; lauf "warte 4500\nspielt 1\nweltname Fremd_[nobasalt] 320 -64\n$O\n$Z\nlaufe 800\nbild testdaten/n7.ppm"; farbe n7 FFFFFF nein "gesperrt"; soll log.txt "Hitboxes gesperrt"
echo "== Server Safe"; neu hitboxes '{"serverSicher":true}'; lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nlaufe 500\nbild testdaten/n8.ppm"; farbe n8 FFFFFF nein "gesperrt"
echo "== F3 + G, F3 + B: schaltet, Minecraft bekommt die Tasten nicht"; neu f3,freecam
lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nrunter 72\nrunter 47\nspielsoll 47 0\nhoch 47\nrunter 42\nspielsoll 42 0\nhoch 42\nhoch 72\nlaufe 600\nbild testdaten/n9.ppm\nrunter 42\nspielsoll 42 1\nhoch 42"
png n9; farbe n9 FFD84A ja "Chunk Borders an"; nicht log.txt "Freecam"
python - "$D/einstellungen.json" <<'P' || F=1
import json,sys
t=json.load(open(sys.argv[1]))["teile"]; ok=t["chunks"]["an"] and t["hitboxes"]["an"]; print("   %s: beide gespeichert an"%("ok" if ok else "FEHLER")); raise SystemExit(not ok)
P
echo "== Food"; neu food '{"teile":{"food":{"an":true,"zahlen":true}}}'
lauf "warte 4500\nspielt 1\n$O\ndabei an\nhunger 13 5\nhand cooked_beef\nlaufe 600\nbild testdaten/f1.ppm\nhand diamond\nlaufe 400\nbild testdaten/f2.ppm\nhunger 20 20\nlaufe 400\nbild testdaten/f3.ppm\nspielart 1\nlaufe 400\nbild testdaten/f4.ppm\nspielart 5\nweltart 1\nlaufe 400\nbild testdaten/f5.ppm\nweltart 0\nlaufe 400\nbild testdaten/f6.ppm"; farbe f4 FFD21F nein "im Kreativmodus nichts"; farbe f5 FFD21F nein "Standard der Welt = Kreativ: nichts"; farbe f6 FFD21F ja "Standard der Welt = Überleben: da"; farbe f1 55FF55 ja "Vorschau in Grün"; farbe f2 55FF55 nein "ohne Essen keine Vorschau"; nicht log.txt abgeschaltet
echo "== VSync"; zeitmass() { python - testdaten/aus.txt "$1" <<'P' || F=1
import re,sys
z=[float(x) for x in re.findall(r"Bildzeit ([\d.]+)",open(sys.argv[1],errors="replace").read())]; print("   Bildzeiten mit vsync 0, 3:",z); raise SystemExit(len(z)!=2)
P
}
neu ''; lauf "warte 4500\nvsync 0\nbildzeit\nvsync 3\nbildzeit"; zeitmass
neu vsync; lauf "warte 4500\nvsync 0\nbildzeit\nvsync 3\nbildzeit"; zeitmass
echo "== Ausfälle: nur das eine Teil"; neu chunks,hitboxes,food
lauf "warte 4500\nspielt 1\n$W\n$O\nwesen kaputt\nlaufe 2500"; soll log.txt "Teil hitboxes abgeschaltet"; nicht log.txt "Teil \(chunks\|food\) abgeschaltet"
echo "== World Map: M öffnet, ziehen, zoomen, Waypoint, nach Neustart noch da"; neu worldmap,waypoints
lauf "warte 4500\nspielt 1\nweltname Karte 320 -64\n$O\nlaufe 4000\ntaste 4D\nlaufe 1500\nbild testdaten/w1.ppm\nmaus 900 500\nrad 2\nlaufe 600\nbild testdaten/w2.ppm\nlinks 1000 450\nlinks 1000 450\nlaufe 400\nzieh 900 500 700 400\nlaufe 600\nbild testdaten/w3.ppm\ntaste 4D\nwarte 500\nbild testdaten/w4.ppm\nlaufe 16500"
nicht log.txt abgeschaltet; soll waypoints.json "Waypoint 1"; ls "$D"/karten/*/0/*.karte > /dev/null && echo "   ok: gespeichert" || { echo "   FEHLER: nichts gespeichert"; F=1; }
lauf "warte 4500\nspielt 1\nweltname Karte 320 -64\nort 900 90 900 0 plains\nlaufe 1500\ntaste 4D\nlaufe 500\nzieh 300 300 1500 900\nlaufe 100\nzieh 300 300 1500 900\nlaufe 1500\nbild testdaten/w5.ppm"
echo "== World Map defekt: schließt, Spiel läuft"; neu worldmap '{"entwickler":{"kaputt":{"worldmap":"betrieb"}}}'; lauf "warte 4500\nspielt 1\nweltname Karte 320 -64\n$O\nlaufe 500\ntaste 4D\nwarte 500\nspielt 1\nrunter 57\nspielsoll 57 1"; soll log.txt "Teil worldmap abgeschaltet"
echo "== Notes: schreiben, umbrechen, anheften"; neu notes
lauf "warte 4500\nspielt 1\n$O\nlaufe 300\ntaste 4E\nwarte 500\nlinks 630 347\nwarte 200\ntext Diamonds~at~-120~11~340|Bring~more~torches,~food~and~a~bed~for~the~night~because~it~is~a~long~way~home\nwarte 200\nbild testdaten/z1.ppm\ntaste 1B\nlinks 1285 409\nwarte 300\nbild testdaten/z2.ppm\ntaste 1B\nspielt 1\nlaufe 500\nbild testdaten/z3.ppm"; soll notes.json "Diamonds at -120 11 340.nBring more torches"; soll notes.json '"fest": true'
echo "== Armor Trims"; neu ''
lauf "warte 4500\ntaste A1\nwarte 400\nlinks 1250 256\ntext trims\nwarte 300\nlinks 700 380\nwarte 2500\nbild testdaten/t1.ppm\nzieh 650 600 750 620\nwarte 600\nbild testdaten/t2.ppm"; nicht log.txt abgeschaltet
echo "== Mouse Tweaks: Umschalt + ziehen klickt je Feld, ohne Umschalt und beim Spielen nicht"; neu mousetweaks
Z="druck 900 500\nmaus 960 500\nwarte 200\nmaus 1020 500\nwarte 200\nmaus 1030 500\nwarte 200\nlos 1030 500\nmaus 1200 500\nwarte 200"
lauf "warte 4500\nspielbekam 0\nrunter A0\n$Z\nhoch A0\nspielbekam 4\n$Z\nspielbekam 1\nspielt 1\nrunter A0\n$Z\nhoch A0\nspielbekam 2"
lauf "warte 4500\ngi 100 50 120 1 0\ngisoll 100 50 120 1 0\nrunter A0\ndruck 900 500\nwarte 100\ngisoll 100 50 120 1 0\nmaus 960 500\ngisoll 100 50 120 0 0\nwarte 400\ngisoll 100 50 120 1 0\nlos 960 500\nhoch A0"  # dasselbe am Gerät
neu ''; lauf "warte 4500\nrunter A0\n$Z\nhoch A0\nspielbekam 2"
echo "== Locked Trades: nur in erlaubten Welten"; neu trades
lauf "warte 4500\nhandelsoll 0\nspielt 1\nweltname Meine_[Trades] 320 -64\n$O\nlaufe 500\nhandelsoll 1\nspielt 0\nlaufe 500\nhandelsoll 1\nweltname Fremder_Server 320 -64\nlaufe 800\nhandelsoll 0\nweltname Meine_[Trades] 320 -64\nlaufe 800\nhandelsoll 1\nwarte 100\nhandelsoll 2\nhandelsoll 0\nlaufe 500\nhandelsoll 0"; soll log.txt "Locked Trades gesperrt"; soll log.txt "Locked Trades erlaubt"; soll log.txt "trades.*abgeschaltet"
neu ''; lauf "warte 4500\nspielt 1\nweltname Meine_[Trades] 320 -64\n$O\nlaufe 500\nhandelsoll 0"
neu trades '{"serverSicher":true}'; lauf "warte 4500\nspielt 1\nweltname Meine_[Trades] 320 -64\n$O\nlaufe 500\nhandelsoll 0"
echo "== Auswahllisten, Food steht nicht im HUD-Editor"; neu armor,food
lauf "warte 4500\ntaste A1\nwarte 400\nlinks 1250 256\ntext armor\nwarte 300\nrechts 700 380\nwarte 400\nlinks 1280 645\nwarte 300\nbild testdaten/l1.ppm\nlinks 1280 715\nwarte 300\ntaste 1B\nlinks 830 256\nwarte 600\nbild testdaten/l2.ppm\nzieh 1100 935 900 700\nwarte 400\nbild testdaten/l3.ppm"; nicht einstellungen.json '"balken"'; farbe l2 FFD21F nein "Food nicht im HUD-Editor"
echo "== Einstellungen"; neu chunks,hitboxes,food,vsync
lauf "warte 4500\ntaste A1\nwarte 500\nbild testdaten/e1.ppm\nmaus 1000 600\nrad -30\nwarte 300\nbild testdaten/e2.ppm"; png n1 n2 n3 n4 n5 n6 f1 f2 f3 f4 w1 w2 w3 w4 w5 z1 z2 z3 t1 t2 l1 l2 l3 e1 e2
[ $F = 0 ] && echo "NEUN BESTANDEN" || { echo "NEUN FEHLERHAFT"; tail -20 "$D/log.txt"; }
exit $F
