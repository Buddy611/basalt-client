#!/bin/bash
# Minecrafts eigene Koordinaten ausblenden: Der Wunsch muss im Pack landen, auch nach einer frischen Installation des Packs
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/koordinaten-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
pack() { cp -r ../../pack/build/basalt_client/. "$M/"; }
start() { printf "warte 3500\n$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
ist() { if grep -q "\"\$basalt_ohne_koordinaten\": $2" "$M/ui/_global_variables.json" && python -c "import json,sys;json.load(open(sys.argv[1],encoding='utf-8'))" "$(cygpath -m "$M/ui/_global_variables.json")"; then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
wunsch() { echo "{\"teile\":{\"coordinates\":{\"an\":true,\"ohneOriginal\":$1}}}" > "$D/einstellungen.json"; }
pack; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
start; ist "am Anfang sichtbar" false
KLICK='taste A1\nwarte 400\nrechts 1230 500\nwarte 400\nlinks 1408 560\nwarte 900'
wunsch false; start "$KLICK"; ist "angeklickt: ausgeblendet" true; grep -q '"ohneOriginal": true' "$D/einstellungen.json" && echo "   ok: gespeichert" || { echo "   FEHLER: nicht gespeichert"; F=1; }
start "$KLICK"; ist "noch einmal angeklickt: sichtbar" false
wunsch true; start; ist "ausgeblendet" true
pack; start; ist "nach neuer Pack-Installation wieder ausgeblendet" true
wunsch false; start; ist "wieder sichtbar" false
[ $F = 0 ] && echo "KOORDINATEN BESTANDEN" || { echo "KOORDINATEN FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
