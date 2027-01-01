#!/bin/bash
# Client-Tests nebeneinander, jeder in einer eigenen Kopie (sie teilen sich sonst testdaten/skript.txt).
# Aufruf: bash test/parallel.sh raus namen module ... oder „alle“ (Gesamttest)   Ausgaben und Bilder liegen in $TEMP/basalt-tests/<name>
Q="$(cd "$(dirname "$0")/.." && pwd)"; Z="$TEMP/basalt-tests"; mkdir -p "$Z"; ZUGLEICH=${ZUGLEICH:-4}
[ "$1" = alle ] && set -- ablauf neun klar module stufe3 trash hoehe freecam profile namen umschalten niedrig meldungen raus rechner ort koordinaten update packliste doppel infobox farbrad rahmen beine tasten effekte bewegung zurueck kreuz chat ecke
eins() {
  local z="$Z/$1"; mkdir -p "$z/client/build/testdaten" "$z/pack" "$z/teilen"
  cp -r "$Q/build/spiel" "$Q/build/tests.exe" "$z/client/build/"; cp -r "$Q/test" "$z/client/"; cp "$Q/../teilen/version.txt" "$z/teilen/"
  cp -r "$Q/../pack/build" "$Q/../pack/kern" "$Q/../pack/pause" "$z/pack/"
  NUR=1 timeout 900 bash "$z/client/test/$1.sh" > "$z/aus.txt" 2>&1; echo $? > "$z/ende.txt"
}
for n in "$@"; do while [ "$(jobs -rp | wc -l)" -ge $ZUGLEICH ]; do wait -n; done; eins "$n" & done; wait
F=0; for n in "$@"; do echo "$n: $(tail -1 "$Z/$n/aus.txt") ($(grep -c 'ok:' "$Z/$n/aus.txt") ok)"; [ "$(cat "$Z/$n/ende.txt")" = 0 ] || { F=1; grep -E "FEHL|unbekannt" "$Z/$n/aus.txt" | head -8; }; done
exit $F
