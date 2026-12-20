#!/bin/bash
# Freecam im Ersatzprogramm: Fliegen, Wände, Erlaubnis, Rückkehr, Ausfälle
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/freecam"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0; NEU=freecam,outline,fps
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen: Item-Bilder aus dem eigenen Spiel
python -c "
b=b''.join(bytes((120,160,210,255) if y<540 else (70,110,60,255))*1920 for y in range(1080)); open('testdaten/land.rgba','wb').write(b)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; python - "$NEU" "$1" > "$D/einstellungen.json" <<'P'
import json,sys
print(json.dumps({"teile":{n:{"an":True} for n in sys.argv[1].split(",")},"entwickler":{"kaputt":json.loads("{"+sys.argv[2]+"}")}}))
P
}
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
soll() { if grep -q "$2" "$D/$1"; then echo "   ok: $2"; else echo "   FEHLT in $1: $2"; F=1; fi; }
nicht() { if grep -q "$2" "$D/$1"; then echo "   FEHLER in $1: $2"; F=1; else echo "   ok: kein $2"; fi; }
png() { python -c "
from PIL import Image
import sys
for n in sys.argv[1:]: Image.open('testdaten/%s.ppm'%n).save('testdaten/%s.png'%n)" "$@"; }
O='ort 5.5 68 10.5 200 plains'

AN="weltname Bau[FreeCam] 320 -64\nort 5.5 64 5.5 -90 plains\nlaufe 700\nrunter 47\nlaufe 200\nhoch 47"
echo "== Fliegen und Wände"; neu
lauf "warte 4500\nspielt 1\nwand 12 64\nrunter 57\nhoch 57\n$AN\nkamera 0 0 0\nrunter 57\nlaufe 400\nkamera + 0 0\nbild testdaten/f1.ppm\nlaufe 900\nhoch 57\nkamera 6.15 0 0\nrunter 41\nlaufe 300\nhoch 41\nkamera 6.15 0 -\nrunter A0\nlaufe 700\nhoch A0\nkamera 6.15 -1.27 -\nrunter 20\nlaufe 6000\nhoch 20\nrunter 47\nlaufe 200\nhoch 47\nkamera 0 0 0\nwarte 400"; png f1; nicht log.txt abgeschaltet
echo "== Reichweite"; neu
lauf "warte 4500\nspielt 1\n${AN/\[FreeCam\]/}\nrunter 20\nlaufe 6000\nhoch 20\nkamera 0 48 0"
neu; lauf "warte 4500\nspielt 1\n$AN\nrunter 57\nlaufe 6000\nhoch 57\nkameraweiter 52"
echo "== Spiel bekommt keine Tasten"; neu
lauf "warte 4500\nspielt 1\ngi 100 50 120 0 87\ngisoll 100 50 120 0 87\n$AN\ngi 150 70 240 1 87\ngisoll 150 70 120 0 0\ngi 150 70 240 0 27\ngisoll 150 70 120 0 27\nrunter 47\nlaufe 200\nhoch 47\ngi 160 70 240 0 0\ngisoll 160 70 120 0 0\ngi 170 70 360 1 87\ngisoll 170 70 240 1 87"
echo "== Eigene Figur zu sehen"; neu
lauf "warte 4500\nspielt 1\nansichtsoll 0\n$AN\nansichtsoll 1\nrunter 47\nlaufe 200\nhoch 47\nwarte 400\nansichtsoll 0"
neu; echo '{"teile":{"freecam":{"an":true,"selbst":false}}}' > "$D/einstellungen.json"; lauf "warte 4500\nspielt 1\n$AN\nansichtsoll 0"
echo "== Server ohne [freecam]: nur mit Kollision, auch mit Schalter"; neu; echo '{"teile":{"freecam":{"an":true,"durch":true}}}' > "$D/einstellungen.json"
lauf "warte 4500\nspielt 1\nwand 12 64\n${AN/\[FreeCam\]/}\nrunter 57\nlaufe 1300\nkamera 6.15 0 0\nbild testdaten/f2.ppm"; png f2
echo "== Realm"; neu
lauf "warte 4500\nspielt 1\nrealm 2\n${AN/\[FreeCam\]/}\nrunter 57\nlaufe 400\nkamera + 0 0"; soll log.txt "Freecam erlaubt.*Realm ja"
for r in 0 kaputt; do neu; lauf "warte 4500\nspielt 1\nrealm $r\n${AN/\[FreeCam\]/}\nwand 12 64\nrunter 57\nlaufe 1300\nkamera 6.15 0 0"; soll log.txt "Freecam nur mit Kollision"; done
echo "== Durch Wände: im Realm immer, mit [freecam] nur eingeschaltet"; FLUG="runter 57\nlaufe 1300\nhoch 57"
neu; lauf "warte 4500\nspielt 1\nwand 12 64\nrealm 2\n${AN/\[FreeCam\]/}\n$FLUG\nkameraweiter 8"; nicht log.txt abgeschaltet
neu; lauf "warte 4500\nspielt 1\nwand 12 64\n$AN\n$FLUG\nkamera 6.15 0 0"
neu; echo '{"teile":{"freecam":{"an":true,"durch":true}}}' > "$D/einstellungen.json"; lauf "warte 4500\nspielt 1\nwand 12 64\n$AN\n$FLUG\nkameraweiter 8"
echo "== Getroffen, Inventar auf, Aufruf bleibt aus"; neu
lauf "warte 4500\nspielt 1\n$AN\nrunter 57\nlaufe 800\nkamera + 0 0\nschiebe 0.8 0 0\nlaufe 200\nkamera 0 0 0\nbild testdaten/f3.ppm\nhoch 57\nlaufe 200\nrunter 47\nlaufe 200\nhoch 47\nrunter 57\nlaufe 800\nkamera + 0 0\nspielt 0\nlaufe 200\nkamera 0 0 0"; png f3
echo "== Ausfälle"; neu
lauf "warte 4500\nspielt 1\n$AN\nstrahlkaputt\nrunter 57\nlaufe 400\nkamera 0 0 0\nlaufe 200"; soll log.txt "Teil freecam abgeschaltet"; nicht log.txt "Teil \(outline\|fps\) abgeschaltet"
neu '"freecam":"pruefung"'; lauf "warte 4500\nspielt 1\n$AN\nrunter 57\nlaufe 400\nkamera 0 0 0"
echo "== Einstellungen"; neu
lauf "warte 4500\ntaste A1\nwarte 500\nmaus 1000 600\nrad -12\nwarte 300\nbild testdaten/f4.ppm"; png f4
[ $F = 0 ] && echo "FREECAM BESTANDEN" || echo "FREECAM FEHLERHAFT"
exit $F
