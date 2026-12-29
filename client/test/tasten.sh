#!/bin/bash
# Hotkey-Seite über F3 + Q, Taste dort ändern; Info Box weg, solange die Player List offen ist
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/tasten"; rm -rf "${D:?}"; mkdir -p "$D"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -f testdaten/land.rgba ] || python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
echo '{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"infobox":{"an":true},"playerlist":{"an":true},"zoom":{"an":true}}}' > "$D/einstellungen.json"
printf "warte 4500\nspielt 1\nort 5.5 90 10.5 200 plains\nzeigt 0 89 3 1 1\nlaufe 700\nbild testdaten/k1.ppm\nrunter 09\nlaufe 500\nbild testdaten/k2.ppm\nhoch 09\nlaufe 500\nbild testdaten/k3.ppm\nrunter 72\nrunter 51\nspielsoll 51 0\nhoch 51\nhoch 72\nspielt 0\nwarte 600\nlinks 1300 422\nwarte 300\ntaste 48\nwarte 400\nlinks 1300 764\nwarte 300\ntaste 48\nwarte 400\nbild testdaten/k4.ppm\ntaste 1B\nwarte 700\nspielt 1\nrunter 47\nspielsoll 47 1\nhoch 47\nrunter 51\nspielsoll 51 1\nhoch 51\nwarte 1500\n" > testdaten/skript.txt
./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt 2>/dev/null | tee testdaten/aus.txt | grep -E "ok:|FEHLER|unbekannt"; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1
grep -q abgeschaltet "$D/log.txt" && { echo "   FEHLER: Teil abgeschaltet"; F=1; }
python - "$D/einstellungen.json" <<'P' || F=1
import json,sys
from PIL import Image
t=json.load(open(sys.argv[1],encoding="utf-8"))["teile"]
b=[Image.open("testdaten/k%d.ppm"%i).convert("RGB").crop((860,0,1060,90)) for i in (1,2,3)]
voll=[sum(c for c,p in x.getcolors(1<<20) if max(p)<60) for x in b]  # dunkles Feld der Info Box
F=0
for ok,n in ((t["zoom"]["zoomtaste"]==0x48,"Zoom auf der Seite geändert"),(t["playerlist"]["zeigtaste"]==0x48,"Player List auch"),(voll[0]>2000 and voll[2]>2000 and voll[1]<500,"Info Box bei offener Player List weg %s"%voll),(not t["chunks"]["an"],"nach F3 + Q schaltet G allein nichts")): print("   %s: %s"%("ok" if ok else "FEHLER",n)); F|=not ok
raise SystemExit(F)
P
[ $F = 0 ] && echo "TASTEN BESTANDEN" || { echo "TASTEN FEHLERHAFT"; tail -20 "$D/log.txt"; }
exit $F
