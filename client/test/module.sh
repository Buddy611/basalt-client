#!/bin/bash
# Armor, Item Counter, Effects, Waypoints, Minimap im Ersatzprogramm: Bilder zum Ansehen, Speichern, Ausfälle
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/module"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0; NEU=armor,itemcounter,effects,waypoints,minimap
python -c "
b=b''.join(bytes((120,160,210,255) if y<540 else (70,110,60,255))*1920 for y in range(1080)); open('testdaten/land.rgba','wb').write(b)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; python - "$NEU" "$1" > "$D/einstellungen.json" <<'P'
import json,sys
print(json.dumps({"teile":{n:{"an":True} for n in sys.argv[1].split(",")}|{"coordinates":{"an":True},"waypoints":{"an":True,"schnelltaste":75}},"entwickler":{"kaputt":json.loads("{"+sys.argv[2]+"}")}}))
P
}
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:" testdaten/aus.txt; grep -q FEHLER testdaten/aus.txt && F=1; }
soll() { if grep -q "$2" "$D/$1"; then echo "   ok: $2"; else echo "   FEHLT in $1: $2"; F=1; fi; }
nicht() { if grep -q "$2" "$D/$1"; then echo "   FEHLER in $1: $2"; F=1; else echo "   ok: kein $2"; fi; }
png() { python -c "
from PIL import Image
import sys
for n in sys.argv[1:]: Image.open('testdaten/%s.ppm'%n).save('testdaten/%s.png'%n)" "$@"; }

echo "== Anzeigen, Waypoints, Minimap"; neu
echo '{"welten":{"Meine Welt":[{"name":"Base","x":20,"y":70,"z":-60,"dimension":0,"farbe":15680580},{"name":"Öfen","x":-30,"y":64,"z":-25,"dimension":0,"farbe":16777215},{"name":"Far","x":1500,"y":64,"z":-3000,"dimension":0,"farbe":5214207},{"name":"Netherpunkt","x":0,"y":64,"z":-30,"dimension":1,"farbe":1}]}}' > "$D/waypoints.json"
lauf 'warte 4500\nspielt 1\ndabei an\nort 5.5 68 10.5 180 plains\nlaufe 3500\nbild testdaten/m1.ppm\ndabei block\nneigung 20\nort 5.5 68 10.5 225 plains\nlaufe 600\ntaste 4B\nlaufe 600\nbild testdaten/m2.ppm\nweltname Nether 128 0\nort 5.5 68 10.5 180 hell\nlaufe 900\nbild testdaten/m3.ppm'
soll waypoints.json '"Waypoint 1"'; soll waypoints.json '"Netherpunkt"'; nicht log.txt "abgeschaltet"; png m1 m2 m3
python - <<'P' || F=1
from PIL import Image
k = list(Image.open("testdaten/m1.ppm").convert("RGB").crop((1740, 12, 1908, 180)).getdata())
gruen, blau = sum(g > r + 20 and g > b + 40 for r, g, b in k) / len(k), sum(b > r + 60 and b > g + 60 for r, g, b in k) / len(k)
ok = gruen > .2 and blau > .1
print("   %s: Karte zeigt Gras %d %%, Wasser %d %%" % ("ok" if ok else "FEHLER", gruen * 100, blau * 100)); raise SystemExit(not ok)
P
echo "== Einstellungen"; neu
lauf "$(cat ../test/module_klicks.txt)"; png m4 m5 m6
soll waypoints.json '"name": "Haus"'; soll waypoints.json '"farbe": 1096065'; soll waypoints.json '"an": false'; nicht waypoints.json "Waypoint 1"
echo "== J öffnet nur das Fenster, Settings führt zur Seite und Esc wieder heraus"; neu
lauf 'warte 4500\nspielt 1\nort 5.5 68 10.5 180 plains\nlaufe 800\nspielbekam 0\ntaste 4A\nspielt 0\nlaufe 700\nbild testdaten/w1.ppm\nlinks 1273 257\nlaufe 700\nbild testdaten/w2.ppm\ntaste 1B\nlaufe 900\ntaste 1B\nspielt 1\nlaufe 900\nbild testdaten/w3.ppm'; png w1 w2 w3
[ -f "$D/waypoints.json" ] && grep -q '"name"' "$D/waypoints.json" && { echo "   FEHLER: J hat einen Punkt gesetzt"; F=1; } || echo "   ok: J setzt keinen Punkt"
cmp -s testdaten/w1.ppm testdaten/w2.ppm && { echo "   FEHLER: Settings tut nichts"; F=1; } || echo "   ok: Settings öffnet die Seite"
echo "== Karte rund und mitgedreht"; neu
python - "$D/einstellungen.json" <<'P'
import json,sys
e=json.load(open(sys.argv[1])); e["teile"]["minimap"]|={"rund":True,"drehen":True,"groesse":200,"bloecke":96}; json.dump(e,open(sys.argv[1],"w"))
P
echo '{"welten":{"Meine Welt":[{"name":"Vorn","x":65,"y":70,"z":-50,"dimension":0,"farbe":15680580}]}}' > "$D/waypoints.json"
lauf 'warte 4500\nspielt 1\nort 5.5 68 10.5 225 plains\nlaufe 4000\nbild testdaten/m7.ppm\nspielt 0\ntaste A1\nlaufe 300\nlinks 830 257\nlaufe 600\nbild testdaten/m8.ppm'; png m7 m8
echo "== Lesen schlägt fehl"; neu
lauf 'warte 4500\nspielt 1\ndabei kaputt\nort 5.5 68 10.5 180 plains\nlaufe 2500'; soll log.txt "Teil armor abgeschaltet"; soll log.txt "Teil itemcounter abgeschaltet"; nicht log.txt "Teil \(effects\|waypoints\|minimap\|coordinates\) abgeschaltet"

echo "== Nur die Karte fällt aus"; neu
lauf 'warte 4500\nspielt 1\ndabei karte\nort 5.5 68 10.5 180 plains\nlaufe 2500'; soll log.txt "Teil minimap abgeschaltet"; nicht log.txt "Teil \(armor\|itemcounter\|effects\|waypoints\|coordinates\) abgeschaltet"
for t in armor itemcounter effects waypoints minimap; do neu "\"$t\":\"betrieb\""; lauf 'warte 4500\nspielt 1\nort 5.5 68 10.5 180 plains\nlaufe 500'; soll log.txt "Teil $t abgeschaltet"; [ "$(grep -c abgeschaltet "$D/log.txt")" = 1 ] || { echo "   FEHLER: mehr als ein Teil aus"; F=1; }; done
echo "== Armor in jeder Form"; i=0
for a in '"neben":true,"feld":false' '"neben":false,"feld":true' '"neben":false,"feld":false,"prozent":false,"hoechstens":true,"helm":false,"schuhe":false' '"neben":true,"feld":true,"wo":1' '"neben":true,"feld":true,"wo":2' '"neben":true,"feld":false,"wo":1' '"neben":false,"feld":true,"links":true' '"neben":false,"feld":true,"vollWeg":false'; do i=$((i+1)); neu; echo "{\"teile\":{\"armor\":{\"an\":true,$a}}}" > "$D/einstellungen.json"
lauf "warte 4500\nspielt 1\ndabei an\nort 5.5 68 10.5 180 plains\nlaufe 400\nbild testdaten/a$i.ppm"; png a$i; done
[ $F = 0 ] && echo "MODULE BESTANDEN" || echo "MODULE FEHLERHAFT"
exit $F
