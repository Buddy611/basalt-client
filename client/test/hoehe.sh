#!/bin/bash
# Karte auf Höhe des Spielers, Waypoints an Koordinaten, Waypoints auf der Weltkarte anklicken
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/hoehe"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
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
O="ort 5.5 68.62 10.5 180 plains\nweltname Meine[Minimap] 320 -64\nhaus 1"
E='{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"minimap":{"an":true,"ebene":true,"groesse":200,"bloecke":24},"waypoints":{"an":true},"worldmap":{"an":true}}}'
echo "== Karte: Oberfläche, eigene Höhe, 9 tiefer, 14 höher (über dem Dach), ohne Erlaubnis"; neu minimap,waypoints "${E/\"ebene\":true/\"ebene\":false}"
lauf "warte 4500\nspielt 1\n$O\nlaufe 5000\nbild testdaten/h1.ppm"
neu '' "$E"; T9=$(for i in 1 2 3 4 5 6 7 8 9; do printf 'taste 22\\n'; done); T23=$(for i in $(seq 23); do printf 'taste 21\\n'; done)
lauf "warte 4500\nspielt 1\n$O\nlaufe 5000\nbild testdaten/h2.ppm\n${T9}laufe 5000\nbild testdaten/h3.ppm\n${T23}laufe 5000\nbild testdaten/h4.ppm"
soll einstellungen.json '"versatz": 14'; nicht log.txt abgeschaltet
neu '' "$E"; lauf "warte 4500\nspielt 1\n${O/\[Minimap\]/}\nlaufe 8000\nbild testdaten/h5.ppm"; png h1 h2 h3 h4 h5
echo "== Nether: nur mit eigener Höhe eine Karte"; neu '' "$E"; lauf "warte 4500\nspielt 1\n${O/320 -64/128 0}\nlaufe 5000\nbild testdaten/h6.ppm"; png h6
echo "== Waypoint an Koordinaten, dann Name; Unsinn und Esc lassen nichts zurück"; neu '' "$E"
M="taste A1\nlaufe 400\nlinks 1250 256\ntext waypoints\nlaufe 300\nrechts 700 380\nlaufe 400\nmaus 1000 600\nrad -9\nlaufe 300"
lauf "warte 4500\nspielt 1\n$O\nlaufe 800\nspielt 0\n$M\nlinks 1024 666\ntext 100,64,-200\ntaste 0D\ntext Dorf\ntaste 0D\nlaufe 300\nbild testdaten/h7.ppm\nlinks 1024 666\ntext quatsch\ntaste 0D\nlaufe 200\nlinks 1024 666\ntaste 1B\nlaufe 200\nlinks 1000 767\ntext 7,-9\ntaste 0D\nlinks 950 744\nlaufe 300\nbild testdaten/h9.ppm"; png h7 h9
punkt() { python - "$D/waypoints.json" "$1" <<'P' || F=1
import json,sys
z=[[q[k] for k in ("name","x","y","z","dimension")] for q in json.load(open(sys.argv[1],encoding="utf-8"))["welten"]["Meine[Minimap]"]]
gut=z==json.loads(sys.argv[2]); print("   ok:" if gut else "   FEHLER:",z); raise SystemExit(not gut)
P
}
punkt '[["Dorf",7,64,-9,1]]'
echo "== Weltkarte: Waypoint anklicken, umbenennen, verschieben, löschen"; neu '' "$E"
echo '{"welten":{"Meine[Minimap]":[{"name":"Alt","x":5,"y":68,"z":10,"dimension":0,"farbe":15680580},{"name":"Bleibt","x":60,"y":68,"z":10,"dimension":0,"farbe":5214207}]}}' > "$D/waypoints.json"
lauf "warte 4500\nspielt 1\n$O\nlaufe 3000\ntaste 4D\nlaufe 800\nlinks 960 549\nlaufe 300\nbild testdaten/h8.ppm\nlinks 681 114\ntext Neu\ntaste 0D\nlinks 930 129\ntext 30,70,12\ntaste 0D\nlaufe 300\nbild testdaten/h10.ppm"; png h8 h10
punkt '[["Neu",30,70,12,0],["Bleibt",60,68,10,0]]'
lauf "warte 4500\nspielt 1\n$O\nlaufe 3000\ntaste 4D\nlaufe 800\nlinks 1010 553\nlaufe 300\nlinks 1316 114\nlaufe 200\nlinks 1316 114\nlaufe 300"
punkt '[["Bleibt",60,68,10,0]]'
echo "== Im Freien zeigt die eigene Höhe die ganze Oberfläche, verschoben wieder die Höhe"; AUS="${O/5.5 68.62/40.5 68.62}"
neu '' "${E/\"ebene\":true/\"ebene\":false}"; lauf "warte 4500\nspielt 1\n$AUS\nlaufe 6000\nbild testdaten/h13.ppm"
neu '' "$E"; lauf "warte 4500\nspielt 1\n$AUS\nlaufe 7000\nbild testdaten/h14.ppm\ntaste 22\nlaufe 4000\nbild testdaten/h15.ppm"; png h13 h14 h15
cmp -s testdaten/h13.ppm testdaten/h14.ppm && echo "   ok: gleiches Bild wie Oberfläche" || { echo "   FEHLER: anderes Bild als die Oberfläche"; F=1; }
cmp -s testdaten/h14.ppm testdaten/h15.ppm && { echo "   FEHLER: Verschieben ändert nichts"; F=1; } || echo "   ok: verschoben anders"
echo "== Weltkarte mit Höhe: im Haus, 10 tiefer, im Nether, ohne Erlaubnis"; neu '' "$E"
lauf "warte 4500\nspielt 1\n$O\nlaufe 3000\ntaste 4D\nlaufe 800\nlinks 1534 49\nlaufe 7000\nbild testdaten/h16.ppm\nlinks 1271 49\nlaufe 7000\nbild testdaten/h17.ppm\ntaste 21\nlaufe 1000\nlinks 1534 49\nlaufe 600\nbild testdaten/h18.ppm"
neu '' "$E"; lauf "warte 4500\nspielt 1\n${O/320 -64/128 0}\nlaufe 3000\ntaste 4D\nlaufe 800\nbild testdaten/h19.ppm\nlinks 1534 49\nlaufe 7000\nbild testdaten/h20.ppm"
neu '' "$E"; lauf "warte 4500\nspielt 1\n${O/\[Minimap\]/}\nlaufe 3000\ntaste 4D\nlaufe 800\nlinks 1534 49\nlaufe 600\nbild testdaten/h21.ppm"; nicht log.txt abgeschaltet; png h16 h17 h18 h19 h20 h21
echo "== Locked Trades steht unter Trade Preview"; neu '' "$E"
lauf "warte 4500\nspielt 1\n$O\nlaufe 300\nspielt 0\ntaste A1\nlaufe 400\nlinks 1250 256\ntext trade\nlaufe 300\nbild testdaten/h11.ppm\nrechts 700 380\nlaufe 400\nbild testdaten/h12.ppm"; png h11 h12
[ $F = 0 ] && echo "HOEHE BESTANDEN" || { echo "HOEHE FEHLERHAFT"; exit 1; }
