#!/bin/bash
# Haltbarkeit im Item-Text, Umschalt + Klick auf das Löschfeld leert das Inventar
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/trash"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"
python -c "
b=b''.join(bytes((120,160,210,255) if y<540 else (70,110,60,255))*1920 for y in range(1080)); open('testdaten/land.rgba','wb').write(b)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; python - "$1" "$2" > "$D/einstellungen.json" <<'P'
import json,sys
e={"teile":{n:{"an":False} for n in ("fps","cps","keystrokes","coordinates")}}; e["teile"]|={n:{"an":True} for n in sys.argv[1].split(",") if n}; e|=json.loads(sys.argv[2] or "{}"); print(json.dumps(e))
P
}
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
soll() { if grep -q "$2" "$D/$1"; then echo "   ok: $2"; else echo "   FEHLT in $1: $2"; F=1; fi; }
nicht() { if grep -q "$2" "$D/$1"; then echo "   FEHLER in $1: $2"; F=1; else echo "   ok: kein $2"; fi; }
png() { python -c "
from PIL import Image
import sys
for n in sys.argv[1:]: Image.open('testdaten/%s.ppm'%n).save('testdaten/%s.png'%n)" "$@"; }
python -c "
b=bytearray(b'\x30\x30\x30\xff'*1920*1080)
for y in range(780,844): b[(y*1920+1648)*4:(y*1920+1712)*4]=b'\xb0\x4a\x44\xff'*64
open('testdaten/land.rgba','wb').write(b)"
VOLL=4; O="ort 5.5 68.62 10.5 180 plains\nweltname Meine 320 -64\ndabei an\nlaufe 1000"; KLICK="runter A0\nlinks 1680 812\nhoch A0"
echo "== Haltbarkeit im Text: beschädigt ja, neu nein, unzerstörbar nein, ausgeschaltet nein"; neu durability
lauf "warte 4500\nspielt 1\n$O\ntextsoll 250 1561 Diamond~Pickaxe|§7Durability:~1311~/~1561§r\ntextsoll 0 1561 Diamond~Pickaxe\ntextsoll 0 0 Diamond~Pickaxe"; nicht log.txt abgeschaltet
neu ''; lauf "warte 4500\nspielt 1\n$O\ntextsoll 250 1561 Diamond~Pickaxe"
echo "== Löschfeld: alles weg, auch wenn das Inventar weiter links steht"; neu ''
lauf "warte 4500\nspielt 1\n$O\nspielt 0\nlaufe 300\n$KLICK\nlaufe 9000\ninventarsoll 0"; soll log.txt "Inventar leeren: fertig"
neu ''; lauf "warte 4500\nspielt 1\n$O\nfelder -75\nspielt 0\nlaufe 300\n$KLICK\nlaufe 10000\ninventarsoll 0"; soll log.txt "Inventar leeren: fertig"
echo "== Ohne Umschalt, andere Ansicht, Server Safe: nichts wird gelöscht. Maus bewegt: hört nach dem ersten auf"
neu ''; lauf "warte 4500\nspielt 1\n$O\nspielt 0\nlaufe 300\nlinks 1680 812\nlaufe 3000\ninventarsoll $VOLL"; nicht log.txt "Inventar leeren"
neu ''; lauf "warte 4500\nspielt 1\n$O\nfelder 500\nspielt 0\nlaufe 300\n$KLICK\nlaufe 6000\ninventarsoll $VOLL"; soll log.txt "Felder nicht gefunden"
neu ''; lauf "warte 4500\nspielt 1\n$O\nspielt 0\nlaufe 300\n$KLICK\nlaufe 1000\nmaus 300 300\nlaufe 3000\ninventarsoll 3"; soll log.txt "Maus bewegt"
neu '' '{"serverSicher":true}'; lauf "warte 4500\nspielt 1\n$O\nspielt 0\nlaufe 300\n$KLICK\nlaufe 3000\ninventarsoll $VOLL"; nicht log.txt "Inventar leeren"
RECHTS="rechts 1680 812"
echo "== Großes Kreativ-Inventar: alles weg und danach wieder dieselbe Ansicht"
neu ''; lauf "warte 4500\nspielt 1\n$O\nkreativ 1\nspielt 0\nlaufe 300\n$KLICK\nlaufe 9000\ninventarsoll 0\nkreativsoll 1"; soll log.txt "Inventar leeren: fertig"
echo "== Rechtsklick: nur die Schnellleiste, in allen drei Ansichten"
for a in "felder 0" "felder -75" "kreativ 1"; do neu ''; lauf "warte 4500\nspielt 1\n$O\n$a\nspielt 0\nlaufe 300\n$RECHTS\nlaufe 6000\ninventarsoll 2"; soll log.txt "Hotbar fertig"; done
neu ''; lauf "warte 4500\nspielt 1\n$O\nspielt 0\nlaufe 300\nrechts 300 300\nlaufe 2000\ninventarsoll $VOLL"; nicht log.txt "Inventar leeren"
[ $F = 0 ] && echo "TRASH BESTANDEN" || { echo "TRASH FEHLERHAFT"; exit 1; }
