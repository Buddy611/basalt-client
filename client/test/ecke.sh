#!/bin/bash
# HUD-Editor: Chat verschieben, Anzeigen an der Ecke größer und kleiner ziehen
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/ecke-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
python -c "open('testdaten/land.rgba','wb').write(b'\x46\x6e\x3c\xff'*1920*1080)"
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
echo '{"teile":{"chat":{"an":true},"minimap":{"an":true},"infobox":{"an":true},"playscreen":{"an":false}}}' > "$D/einstellungen.json"
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null || { echo "   FEHLER: Absturz"; F=1; }; grep -E "ok:|FEHLER|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
wert() { python - "$D/einstellungen.json" "$@" <<'P' || F=1
import json,sys
w=json.load(open(sys.argv[1]))["teile"][sys.argv[2]][sys.argv[3]]; a,b=float(sys.argv[4]),float(sys.argv[5])
ok=a<=w<=b; print("   %s: %s %s = %s (%g bis %g)"%("ok" if ok else "FEHLER",sys.argv[2],sys.argv[3],w,a,b)); sys.exit(not ok)
P
}
A="warte 4500\nspielt 1\nlaufe 500\nchatort 0 0\nspielt 0\ntaste A1\nwarte 400\nlinks 829 257\nwarte 700"
echo "== Ecke"; lauf "$A\nzieh 124 62 228 96\nwarte 200\nzieh 1139 80 1229 116\nwarte 200\nzieh 1908 206 1820 105\nwarte 200\nzieh 1276 916 956 916\nwarte 100\nbild testdaten/e2.ppm\nwarte 1500"
wert fps groesse 195 200; wert fps x 24 24; wert infobox groesse 145 155; wert infobox x 7000 7000; wert minimap groesse 50 55; wert minimap x 1700 1740; wert chat breite 75 75; wert chat schrift 75 75; wert chat y 9000 9000
echo "== zu klein geht nicht"; lauf "$A\nzieh 228 96 30 36\nwarte 200\nwarte 1500"; wert fps groesse 50 50
echo '{"teile":{"chat":{"an":true},"playscreen":{"an":false}}}' > "$D/einstellungen.json"
echo "== Chat verschieben"; lauf "$A\nmaus 600 760\nzieh 600 760 920 560\nbild testdaten/e3.ppm\nspielt 1\nwarte 300\nchatort 80 -50\nspielt 0\nlinks 960 633\nwarte 600\nbild testdaten/e4.ppm\nwarte 1500"
wert chat x 312 328; wert chat y 496 512
echo "== nach Neustart gleich, unten bleibt unten"; lauf "warte 4500\nspielt 1\nwarte 300\nchatort 80 -50"
echo '{"teile":{"chat":{"an":false,"x":320,"y":504},"playscreen":{"an":false}}}' > "$D/einstellungen.json"; echo "== Modul aus"; lauf "warte 4500\nspielt 1\nwarte 300\nchatort 0 0"
[ $F = 0 ] && echo "ECKE BESTANDEN" || { echo "ECKE FEHLERHAFT"; tail -20 "$D/log.txt"; }
exit $F
