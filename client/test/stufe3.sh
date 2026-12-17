#!/bin/bash
# Freelook, F3 Screen, Player List, Block Outline, Shulker Preview im Ersatzprogramm: Bilder zum Ansehen, Verhalten, Ausfälle
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/stufe3"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0; NEU=freelook,f3,playerlist,outline,shulker
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen: Item-Bilder aus dem eigenen Spiel
python -c "
b=b''.join(bytes((120,160,210,255) if y<540 else (70,110,60,255))*1920 for y in range(1080)); open('testdaten/land.rgba','wb').write(b)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; python - "$NEU" "$1" > "$D/einstellungen.json" <<'P'
import json,sys
print(json.dumps({"teile":{n:{"an":True} for n in sys.argv[1].split(",")},"entwickler":{"kaputt":json.loads("{"+sys.argv[2]+"}")}}))
P
}
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
soll() { if grep -q "$2" "$D/$1"; then echo "   ok: $2"; else echo "   FEHLT in $1: $2"; F=1; fi; }
nicht() { if grep -q "$2" "$D/$1"; then echo "   FEHLER in $1: $2"; F=1; else echo "   ok: kein $2"; fi; }
png() { python -c "
from PIL import Image
import sys
for n in sys.argv[1:]: Image.open('testdaten/%s.ppm'%n).save('testdaten/%s.png'%n)" "$@"; }
O='ort 5.5 68 10.5 200 plains'

echo "== Freelook"; neu
lauf "warte 4500\nspielt 1\n$O\nansichtsoll 0\nfigursoll 1\nrunter 56\nwarte 100\nansichtsoll 1\nfigursoll 0\nhoch 56\nwarte 300\nansichtsoll 0\nfigursoll 0\nwarte 400\nfigursoll 1\nansicht 2 0\nrunter 56\nwarte 100\nansichtsoll 2\nhoch 56\nansicht 0 0\nwarte 600\nrunter 56\nwarte 100\nspielt 0\nwarte 600\nansichtsoll 0\nfigursoll 1"
neu; python - "$D/einstellungen.json" <<'P'
import json,sys
e=json.load(open(sys.argv[1])); e["serverSicher"]=True; json.dump(e,open(sys.argv[1],"w"))
P
echo "== Freelook mit Server Safe"; lauf "warte 4500\nspielt 1\n$O\nrunter 56\nwarte 100\nansichtsoll 0\nfigursoll 1"
echo "== Rahmen, F3, Spielerliste"; neu
lauf "warte 4500\nspielt 1\nneigung 25\n$O\nzeigt 6 67 7 1 1\nlaufe 600\nbild testdaten/s1.ppm\nzeigt 6 67 8 1 0.5\ntaste 72\nlaufe 600\nbild testdaten/s2.ppm\ntaste 72\nspieler Zoe alex Buddy611 Steve\nrunter 09\nlaufe 600\nbild testdaten/s3.ppm\nhoch 09\nansicht 1 4\nlaufe 300\nbild testdaten/s4.ppm\nzeigt weg\nlaufe 300\nbild testdaten/s5.ppm"; png s1 s2 s3 s4 s5; nicht log.txt abgeschaltet
python - <<'P' || F=1
from PIL import Image, ImageChops
a, e = Image.open("testdaten/s1.ppm"), Image.open("testdaten/s5.ppm")
r = ImageChops.difference(a.crop((300, 0, 1920, 1080)), e.crop((300, 0, 1920, 1080))).getbbox()  # links stehen die Anzeigen mit wechselnder FPS-Zahl
ok = r is not None and r[0] > 100 and r[2] < 1200
print("   %s: Rahmen bei %s, ohne Ziel weg" % ("ok" if ok else "FEHLER", r)); raise SystemExit(not ok)
P
echo "== Shulkerkiste"; neu
K="kiste diamond 64 golden_apple 12 enchanted_golden_apple 3 arrow 64 oak_planks 64 grass_block 32 stone 64 torch 16 glass 8 oak_stairs 20 stone_slab 40 sea_lantern 4 wooden_pickaxe 1 cooked_beef 33 redstone 64 totem_of_undying 1 firework_rocket 64 iron_chain 7 oak_leaves 9 black_dye 5 water_bucket 1 gibt_es_nicht 2 ender_pearl 16 slime_ball 5 shulker_box 1 cobblestone 64 oak_log 64"
lauf "warte 4500\nmaus 900 700\n$K\nwarte 6000\nbild testdaten/k1.ppm\nmaus 1800 60\nwarte 200\nbild testdaten/k2.ppm\nkiste weg\nwarte 500\nbild testdaten/k3.ppm\nspielt 1\n$K\nwarte 300\nbild testdaten/k4.ppm"; png k1 k2 k3 k4; nicht log.txt abgeschaltet
echo "== Einstellungen"; neu
lauf "warte 4500\ntaste A1\nwarte 500\nmaus 1000 600\nrad -12\nwarte 300\nbild testdaten/e0.ppm\nrechts 1226 380\nwarte 400\nbild testdaten/e1.ppm\ntaste 1B\nwarte 300\nrad -12\nwarte 300\nrechts 797 500\nwarte 400\nbild testdaten/e2.ppm\ntaste 1B\nwarte 300\nrad -12\nwarte 300\nrechts 1226 500\nwarte 400\nbild testdaten/e3.ppm\ntaste 1B\nwarte 300\nrad -12\nwarte 300\nrechts 797 620\nwarte 400\nbild testdaten/e4.ppm\ntaste 1B\nwarte 300\nrad -12\nwarte 300\nrechts 1226 620\nwarte 400\nbild testdaten/e5.ppm\ntaste 1B\nwarte 300\nrad -12\nwarte 300\n"; png e0 e1 e2 e3 e4 e5
echo "== Ausfälle"; neu
lauf "warte 4500\nspielt 1\n$O\nzeigt kaputt\nlaufe 2500"; soll log.txt "Teil outline abgeschaltet"; nicht log.txt "Teil \(f3\|playerlist\|shulker\|freelook\) abgeschaltet"
neu; lauf "warte 4500\nspielt 1\n$O\nspieler kaputt\nrunter 09\nlaufe 2500"; soll log.txt "Teil playerlist abgeschaltet"; nicht log.txt "Teil \(f3\|outline\|shulker\|freelook\) abgeschaltet"
neu; lauf "warte 4500\nkiste kaputt\nwarte 500"; soll log.txt "Teil shulker abgeschaltet"; nicht log.txt "Teil \(f3\|outline\|playerlist\|freelook\) abgeschaltet"
for t in f3 playerlist outline shulker; do neu "\"$t\":\"betrieb\""; lauf "warte 4500\nkiste arrow 5\nspielt 1\n$O\nzeigt 6 67 7 1 1\ntaste 72\nspieler Steve\nrunter 09\nlaufe 500"; soll log.txt "Teil $t abgeschaltet"; [ "$(grep -c abgeschaltet "$D/log.txt")" = 1 ] || { echo "   FEHLER: nicht genau ein Teil aus"; F=1; }; done
neu '"freelook":"pruefung"'; lauf "warte 4500\nspielt 1\nrunter 56\nwarte 100\nansichtsoll 0\nfigursoll 1"
[ $F = 0 ] && echo "STUFE 3 BESTANDEN" || echo "STUFE 3 FEHLERHAFT"
exit $F
