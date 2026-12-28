#!/bin/bash
# Calculator: tippen, Items und Ort einsetzen, Verlauf, schließen, Defekt
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/rechner"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"
python -c "open('testdaten/land.rgba','wb').write(b'\x46\x6e\x3c\xff'*1920*1080)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; echo "{\"teile\":{\"calculator\":{\"an\":true},\"fps\":{\"an\":false},\"cps\":{\"an\":false},\"keystrokes\":{\"an\":false},\"coordinates\":{\"an\":false}}$1}" > "$D/einstellungen.json"; }
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
gleich() { python -c "
import sys
from PIL import Image
a,b,soll,name=sys.argv[1:]; q=[Image.open('testdaten/%s.ppm'%n) for n in (a,b)]
for n,i in zip((a,b),q): i.save('testdaten/%s.png'%n)
ok=(q[0].tobytes()==q[1].tobytes())==(soll=='gleich'); print('   ok:' if ok else '   FEHLER:',name); sys.exit(not ok)" "$@" || F=1; }
A="warte 4500\nspielt 1\nort -120.5 65.62 340.5 180 plains\nweltname Meine 320 -64\nlaufe 800\nbild testdaten/r0.ppm\nspielbekam 0\ntaste 4B\nspielt 0\nlaufe 1500"
echo "== Tippen, Klammer mit Umschalt, Enter, Esc zurück ins Spiel"; neu
lauf "$A\nbild testdaten/r1.ppm\ntext 3*(64+8\nlaufe 200\nbild testdaten/r2.ppm\ntaste A1\nlaufe 300\ntext )|\nlaufe 200\nbild testdaten/r3.ppm\nspielbekam 1\ntaste 1B\nspielt 1\nlaufe 900\nbild testdaten/r4.ppm"
gleich r0 r4 gleich "Esc führt zurück ins Spiel"; gleich r1 r2 anders "Rechnung steht da"; gleich r2 r3 anders "Ergebnis steht da"
echo "== Items, Ort und Verlauf einsetzen"; neu
lauf "${A/laufe 800/dabei an\\nlaufe 800}\nlaufe 2500\nlinks 1265 465\nlaufe 200\nbild testdaten/r5.ppm\nlinks 1163 386\ntext |\nlaufe 200\nbild testdaten/r6.ppm\nlinks 1342 344\nlaufe 200\ntext 1728*3|\nlinks 1265 480\ntext |\nlaufe 200\nbild testdaten/r7.ppm\nlinks 1265 404\nlaufe 200\nbild testdaten/r8.ppm\nspielbekam 1"
gleich r1 r5 anders "Item eingesetzt"; gleich r5 r6 anders "Koordinate dazu"; gleich r6 r7 anders "aus dem Verlauf"; gleich r7 r8 anders "Verlauf gelöscht"
echo "== Defekt: nur dieses Teil aus"; neu ',"entwickler":{"kaputt":{"calculator":"betrieb"}}'; lauf "$A\ntaste 1B\nwarte 300"
grep -q "Teil calculator abgeschaltet" "$D/log.txt" && ! grep -q "Teil menue abgeschaltet" "$D/log.txt" && echo "   ok: nur calculator abgeschaltet" || { echo "   FEHLER: Defekt"; F=1; }
[ $F = 0 ] && echo "RECHNER BESTANDEN" || { echo "RECHNER FEHLERHAFT"; exit 1; }
