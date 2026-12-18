#!/bin/bash
# Minecrafts Meldungen rücken neben die Minimap: Werte im Pack, auch nach einer Neuinstallation
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/meldungen-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
start() { printf "warte 3500\nspielt 1\nwarte 900\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
pruefe() { if python - "$(cygpath -m "$M/ui/_global_variables.json")" "$2" "$3" <<'P'
import json,sys
w=json.load(open(sys.argv[1],encoding="utf-8")); g,o=w["$basalt_meldung_groesse"],w["$basalt_meldung_ort"]; print("  ",g,o)
assert o==sys.argv[2] and g[1]=="100%" and (g[0]=="100%")==(sys.argv[3]=="0") and 55<=int(g[0][:-1])<=100 and w["$basalt_ohne_koordinaten"] is False
P
then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
karte() { echo "{\"teile\":{\"minimap\":{\"an\":$1,\"x\":$2,\"y\":$3,\"groesse\":100}}}" > "$D/einstellungen.json"; }
pack() { cp -r ../../pack/build/basalt_client/. "$M/"; }
pack; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
karte false 9000 8; start; pruefe "ohne Minimap original" top_middle 0
karte true 9000 8; start; pruefe "Minimap oben rechts" top_left 1
pack; printf "warte 3500\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1; pruefe "nach neuer Pack-Installation, noch im Hauptmenü" top_left 1
karte true 8 8; start; pruefe "Minimap oben links" top_right 1
karte true 9000 700; start; pruefe "Minimap weiter unten: original" top_middle 0
[ $F = 0 ] && echo "MELDUNGEN BESTANDEN" || { echo "MELDUNGEN FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
