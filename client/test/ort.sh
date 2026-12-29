#!/bin/bash
# Anzeige auf der Seite des Moduls verschieben: kleiner Bildschirm, „Move on Screen“ und zurück, „Reset Position“
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/ort"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
python -c "open('testdaten/land.rgba','wb').write(b'\x46\x6e\x3c\xff'*1920*1080)"
rm -rf "${D:?}"/*; mkdir -p "$D"; echo '{"teile":{"cps":{"an":true},"keystrokes":{"an":true}}}' > "$D/einstellungen.json"
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
ort() { python - "$D/einstellungen.json" "$@" <<'P' || F=1
import json,sys
w=json.load(open(sys.argv[1]))["teile"]["fps"]; x,y,name=int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
ok=abs(w["x"]-x)<=8 and abs(w["y"]-y)<=8; print("   ok:" if ok else "   FEHLER:",name,w["x"],w["y"]); sys.exit(not ok)
P
}
A="warte 4500\nspielt 1\nlaufe 500\nspielt 0\ntaste A1\nwarte 400\nlinks 1250 256\ntext fps\nwarte 300\nrechts 700 380\nwarte 400"
lauf "$A\nbild testdaten/o1.ppm\nzieh 609 455 809 555\nwarte 300\nbild testdaten/o2.ppm\nwarte 1500"; ort 1024 532 "auf dem kleinen Bildschirm gezogen"
lauf "$A\nlinks 1130 542\nwarte 700\nbild testdaten/o3.ppm\nlinks 960 903\nwarte 700\nbild testdaten/o4.ppm\nlinks 1130 594\nwarte 1500"; ort 24 32 "HUD-Editor, zurück auf die Seite, Reset"
python -c "
from PIL import Image
for i in '1234': Image.open('testdaten/o%s.ppm'%i).save('testdaten/o%s.png'%i)"
[ $F = 0 ] && echo "ORT BESTANDEN" || { echo "ORT FEHLERHAFT"; exit 1; }
