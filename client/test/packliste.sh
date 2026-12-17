#!/bin/bash
# Start mit Umschalt: Minecraft löscht danach manchmal die Pack-Liste, der Lader holt sie einmal zurück
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/packliste-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; L="$K/global_resource_packs.json"; mkdir -p "$K" "$D/Users/2"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -s testdaten/grau.rgba ] || head -c 921600 /dev/zero > testdaten/grau.rgba; printf 'warte 3000\n' > testdaten/skript.txt
start() { ./spiel/probebild.exe testdaten/grau.rgba 640 360 testdaten/skript.txt > /dev/null 2>&1; }
ohne() { PROBE_UMSCHALT=1 start; }
pruef() { if eval "$2"; then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
PACK='[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]},{"pack_id":"fremd","version":[2,3,4]}]'; drin='grep -q b0dd71c1 "$L" 2>/dev/null'
echo "$PACK" > "$L"; ohne; pruef "ohne Client gestartet" 'grep -q "ohne Client" "$D/log.txt" && ! grep -q "Basalt Client startet" "$D/log.txt"'
rm "$L"; start; pruef "gelöschte Liste kommt zurück, fremdes Pack auch" "$drin && grep -q fremd \"\$L\""
rm "$L"; start; pruef "nach normalem Start nicht noch einmal" "! { $drin; }"
echo "$PACK" > "$L"; ohne; ohne; echo '[]' > "$L"; start; pruef "zweimal Umschalt, leere Liste" "$drin"
ohne; echo '[{"pack_id":"fremd","version":[2,3,4]}]' > "$L"; start; pruef "selbst ausgeschaltet bleibt aus" "! { $drin; }"
rm "$L"; ohne; start; pruef "war vorher aus, bleibt aus" "! { $drin; }"; pruef "kein fremder Ordner angelegt" '[ ! -e "$D/Users/2/games" ]'
[ $F = 0 ] && echo "PACKLISTE BESTANDEN" || { echo "PACKLISTE FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
