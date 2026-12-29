#!/bin/bash
# Doppelklick auf die Weltkarte setzt einen Waypoint, einzelne Klicks und zwei weit auseinander nicht
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/doppel"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -f testdaten/land.rgba ] || python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
rm -rf "${D:?}"/*; mkdir -p "$D"; echo '{"teile":{"fps":{"an":false},"worldmap":{"an":true},"waypoints":{"an":true}}}' > "$D/einstellungen.json"
A="warte 4500\nspielt 1\nweltname Karte 320 -64\nort 5.5 90 10.5 200 plains\nlaufe 1500\ntaste 4D\nlaufe 1500"
lauf() { printf "$A\n$1\nlaufe 400\nbild testdaten/$2.ppm\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt 2>/dev/null | grep -E "FEHLER|unbekannt" && F=1; python -c "
from PIL import Image
Image.open('testdaten/$2.ppm').save('testdaten/$2.png')"; }
zahl() { local n; n=$(grep -o '"name"' "$D/waypoints.json" 2>/dev/null | wc -l); if [ "$n" = "$1" ]; then echo "   ok: $1 Waypoints, $2"; else echo "   FEHLER: $n statt $1, $2"; F=1; fi; }
echo "== Doppelklick auf der Weltkarte"
lauf "links 700 500\nlaufe 900\nlinks 700 500\nlaufe 900\nlinks 700 500\nlinks 1100 700\nlaufe 900\nrechts 900 600" dk0; zahl 0 "einzelne Klicks, auch rechts"
lauf "links 700 500\nlinks 700 500" dk1; zahl 1 "Doppelklick"
[ $F = 0 ] && echo "DOPPELKLICK BESTANDEN" || { echo "DOPPELKLICK FEHLERHAFT"; tail -5 "$D/log.txt"; }
exit $F
