#!/bin/bash
# Farbrad: aufklappen, anklicken, ziehen, Helligkeit, fertige Farben, Farbe eines Waypoints. Dazu der Name der Welt in der Spielerliste
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/farbrad"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -f testdaten/land.rgba ] || python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; echo "$1" > "$D/einstellungen.json"; }
lauf() { printf "$1\n" > testdaten/skript_farbrad.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript_farbrad.txt 2>/dev/null | grep -E "FEHLER|unbekannt" && F=1; for b in $2; do python -c "
from PIL import Image
Image.open('testdaten/$b.ppm').save('testdaten/$b.png')"; done; }
# pruefe <datei> <Pfad in Punkten> <Bedingung mit r g b> <Text>
pruefe() { python - "$D/$1" "$2" "$3" "$4" <<'P' || F=1
import json,sys
w=json.load(open(sys.argv[1],encoding="utf-8"))
for k in sys.argv[2].split("."): w=w[int(k)] if isinstance(w,list) else w[k]
r,g,b=w>>16&255,w>>8&255,w&255; ok=eval(sys.argv[3]); print("   %s: %s (#%06X)"%("ok" if ok else "FEHLER",sys.argv[4],w)); raise SystemExit(not ok)
P
}
O='{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"outline":{"an":true},"waypoints":{"an":true},"playerlist":{"an":true}}}'
A="warte 4500\ntaste A1\nlaufe 400\nlinks 1250 256\ntext outline\nlaufe 300\nrechts 700 380\nlaufe 500\nlinks 1385 615\nlaufe 300"
C=teile.outline.farbe
echo "== Rad: Klick, ziehen bis über den Rand, Helligkeit, zuklappen"
neu "$O"; lauf "$A\nlinks 1130 710\nlaufe 700\nbild testdaten/r1.ppm" r1; pruefe einstellungen.json $C "r==255 and g==b and g<80" "Klick rechts im Rad ist Rot"
neu "$O"; lauf "$A\nzieh 1059 710 700 710\nlaufe 700"; pruefe einstellungen.json $C "r==0 and g>250 and b>250" "bis über den linken Rand gezogen ist volles Türkis"
neu "$O"; lauf "$A\nlinks 1143 710\nzieh 1177 627 1177 710\nlaufe 700"; pruefe einstellungen.json $C "110<r<145 and g<8" "halbe Helligkeit"
neu "$O"; lauf "$A\nzieh 1177 627 1177 900\nlaufe 200\nlinks 1143 710\nlaufe 700"; pruefe einstellungen.json $C "r==255 and g<8" "aus Schwarz wieder eine sichtbare Farbe"
neu "$O"; lauf "$A\nlinks 1385 591\nlaufe 200\nlinks 1130 710\nlaufe 700"; python -c "
import json,sys; f=json.load(open(sys.argv[1],encoding='utf-8'))['teile']['outline'].get('farbe'); ok=f in (None,0xFFFFFF); print('   ok: zugeklappt bleibt die Farbe' if ok else '   FEHLER: Farbe geändert auf %06X'%f); sys.exit(not ok)" "$D/einstellungen.json" || F=1
echo "== World Map: Farbe des Waypoints, Doppelklick im Rad setzt keinen neuen"
P="spielt 1\nweltname Karte 320 -64\nort 5.5 90 10.5 200 plains\nlaufe 4000\ntaste 4D\nlaufe 1500"
neu '{"teile":{"worldmap":{"an":true},"waypoints":{"an":true}}}'
lauf "warte 4500\n$P\nlinks 1000 450\nlinks 1000 450\nlaufe 700\nlinks 556 113\nlaufe 700\nlinks 567 244\nlinks 567 244\nlaufe 700\nbild testdaten/r2.ppm" r2
pruefe waypoints.json welten.Karte.0.farbe "r<120 and g>220 and b>220" "Waypoint ist Türkis"
[ "$(grep -c '"name"' "$D/waypoints.json")" = 1 ] && echo "   ok: nur ein Waypoint" || { echo "   FEHLER: Waypoint durch das Rad gesetzt"; F=1; }
echo "== Player List: Name der Welt an und aus"
L="spielt 1\nweltname Karte 320 -64\nort 5.5 90 10.5 200 plains\nspieler Zoe alex Buddy611 Steve\nrunter 09\nlaufe 1500"
neu "$O"; lauf "warte 4500\n$L\nbild testdaten/r3.ppm" r3
neu "${O/\"playerlist\":\{/\"playerlist\":\{\"welt\":false,}"; lauf "warte 4500\n$L\nbild testdaten/r4.ppm" r4
python - <<'P' || F=1
from PIL import Image
def h(n):  # Höhe der Liste in der Mitte oben
    b=Image.open(f"testdaten/{n}.png").convert("RGB"); g=(120,160,210); return sum(b.getpixel((880,y))!=g for y in range(400))
a,b=h("r3"),h("r4"); ok=10<a-b<40; print("   %s: mit Name %d hoch, ohne %d"%("ok" if ok else "FEHLER",a,b)); raise SystemExit(not ok)
P
[ $F = 0 ] && echo "FARBRAD BESTANDEN" || echo "FARBRAD FEHLGESCHLAGEN"; exit $F
