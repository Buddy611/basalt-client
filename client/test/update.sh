#!/bin/bash
# Update-Hinweis: eigener kleiner Server statt GitHub, ohne Minecraft
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/update-$(date +%H%M%S)"; N="$D-netz"; mkdir -p "$D" "$N"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; PORT=48714; F=0
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
BILD="${BILD:-testdaten/gross.rgba}"
python -m http.server $PORT --bind 127.0.0.1 -d "$(cygpath -w "$N")" > "$N.log" 2>&1 & SRV=$!
export BC_QUELLE=http://127.0.0.1:$PORT; sleep 1.5
soll() { if grep -q "$1" "$D/log.txt"; then echo "   ok: $1"; else echo "   FEHLT: $1"; F=1; fi; }
nicht() { if grep -q "$1" "$D/log.txt"; then echo "   FEHLER, steht da: $1"; F=1; else echo "   ok: nicht $1"; fi; }
lauf() { rm -f "$D/log.txt"; printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe "$BILD" 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null || { echo "   FEHLER: Absturz"; F=1; }; }
gleich() { cmp -s "testdaten/$1.ppm" "testdaten/$2.ppm"; }
V=$(tr -d '\r\n' < ../../teilen/version.txt)
echo "== neuere Version"; echo '{"version":"9.9.9"}' > "$N/version.json"
lauf 'warte 18000\nmaus 5 5\nbild testdaten/u0.ppm\nwarte 5000\nbild testdaten/u1.ppm\ntaste A1\nwarte 500\nbild testdaten/u2.ppm\nlinks 504 440\nwarte 400\nbild testdaten/u3.ppm\nlinks 1370 835\nwarte 500\nbild testdaten/u4.ppm'
soll "neueste Version 9.9.9, Update verfügbar"; soll "würde jetzt öffnen: Download-Seite"; gleich u0 u1 && { echo "   FEHLER: keine Meldung"; F=1; } || echo "   ok: Meldung erscheint"
echo "== gleiche Version"; echo "{\"version\":\"$V\"}" > "$N/version.json"; lauf 'warte 4500\ntaste A1\nwarte 400\nlinks 1370 835\nwarte 500'; soll "nichts zu tun"; nicht "würde jetzt öffnen"
echo "== unlesbar"; echo '<html>' > "$N/version.json"; lauf 'warte 4500'; soll "Antwort unlesbar"
echo "== Seite fehlt"; mv "$N/version.json" "$N/weg"; lauf 'warte 4500'; soll "Antwort 404"
echo "== ausgeschaltet"; mv "$N/weg" "$N/version.json"; echo '{"teile":{"update":{"an":false}}}' > "$D/einstellungen.json"; A=$(grep -c GET "$N.log"); lauf 'warte 4500'; nicht "Update-Prüfung"; [ "$(grep -c GET "$N.log")" = "$A" ] && echo "   ok: keine Anfrage" || { echo "   FEHLER: Anfrage trotz aus"; F=1; }
echo "== kaputt"; echo '{"teile":{},"entwickler":{"kaputt":{"update":"fehler"}}}' > "$D/einstellungen.json"; lauf 'warte 4500'; soll "Teil update: defekt"; soll "Teil fps: an"
echo '{"teile":{}}' > "$D/einstellungen.json"; kill $SRV; sleep 1
echo "== kein Netz"; lauf 'warte 8000'; soll "GitHub nicht erreichbar"; soll "Teil update: an"
[ $F = 0 ] && echo "UPDATE BESTANDEN" || { echo "UPDATE FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
