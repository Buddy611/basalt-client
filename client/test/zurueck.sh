#!/bin/bash
# Kreispfeil an jeder Einstellung: nur diese Zeile bzw. nur diese Gruppe zurück auf den Standard. Dazu die Rollenfarben der Player List
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/zurueck"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -f testdaten/land.rgba ] || python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; echo "{\"teile\":{$1}}" > "$D/einstellungen.json"; }
seite() { printf "warte 4500\nspielt 0\ntaste A1\nlaufe 400\nlinks 1250 256\ntext $1\nlaufe 300\nrechts 700 380\nlaufe 500\nmaus 1000 600\nrad -30\nlaufe 700\n$2\nlaufe 900\nbild testdaten/$3.ppm\n" > testdaten/skript_z.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript_z.txt 2>/dev/null | grep -E "FEHLER|unbekannt" && F=1; }
soll() { python - "$D/einstellungen.json" "$1" "$2" "$3" <<'P' || F=1
import json,sys
sys.stdout.reconfigure(encoding='utf-8')
w=json.load(open(sys.argv[1],encoding="utf-8"))["teile"][sys.argv[2]]; s=json.loads(sys.argv[3]); ist={k:w.get(k) for k in s}
print("   ok:" if ist==s else "   FEHLER:",sys.argv[4],"" if ist==s else ist); raise SystemExit(ist!=s)
P
}
L='"playerlist":{"an":true,"groesse":130,"zahl":false,"welt":false,"besucher":255,"mitglied":7,"operator":65280,"eigen":9}'
echo "== Eine Zeile"; neu "$L"; seite "player~list" "links 878 525" z1; soll playerlist '{"zahl":true,"welt":false,"groesse":130,"operator":65280}' "Schalter zurück, Rest bleibt"
neu "$L"; seite "player~list" "links 1196 563" z2; soll playerlist '{"zahl":false,"welt":false,"groesse":100}' "Regler zurück, Rest bleibt"
echo "== Ganze Gruppe"; neu "$L"; seite "player~list" "links 640 700\nlaufe 700\nlinks 814 690" z3; soll playerlist '{"besucher":10920864,"mitglied":1096065,"operator":15680580,"eigen":5213951,"zahl":false,"groesse":130}' "alle Rollenfarben zurück, Rest bleibt"
echo "== Alte Standardfarben werden zu den neuen, eigene bleiben"; neu '"playerlist":{"an":true,"besucher":10920864,"mitglied":16777215,"operator":16767050,"eigen":47592,"groesse":130}'; seite "player~list" "links 1196 563" z4; soll playerlist '{"operator":15680580,"mitglied":1096065}' "Operator rot"
neu "$L"; seite "player~list" "links 878 525" z5; soll playerlist '{"operator":65280,"mitglied":7}' "eigene Farben"
echo "== Auswahl und Taste"; K='"freelook":{"an":true,"halten":false,"blicktaste":66}'; neu "$K"; seite freelook "links 672 492" z6; soll freelook '{"halten":true,"blicktaste":66}' "Auswahl zurück"
neu "$K"; seite freelook "links 800 455" z7; soll freelook '{"halten":false,"blicktaste":86}' "Taste zurück"
[ $F = 0 ] && echo "ZURUECK BESTANDEN" || echo "ZURUECK FEHLGESCHLAGEN"; exit $F
