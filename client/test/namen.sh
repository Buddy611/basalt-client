#!/bin/bash
# Own Name, Health Indicator, Farben je Rolle in der Player List, [basalt] im Weltnamen
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/namen"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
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
# Anteil der Punkte in dieser Farbe im Bild: farbe <bild> <RRGGBB> <ja|nein> <Text>
farbe() { python - "$@" <<'P' || F=1
from PIL import Image
import sys
b,f,w,t=sys.argv[1:]; z=tuple(int(f[i:i+2],16) for i in (0,2,4)); n=sum(c for c,p in Image.open(f"testdaten/{b}.ppm").convert("RGB").crop((0,0,1400,1080)).getcolors(1<<24) if max(abs(x-y) for x,y in zip(p,z))<4)
ok=(n>30)==(w=="ja"); print("   %s: %s (%d Punkte)"%("ok" if ok else "FEHLER",t,n)); raise SystemExit(not ok)
P
}
O='ort 5.5 90 10.5 200 plains\nwesen 60 90 60 0.6 1.95 256'; N='weltname Meine_Welt 320 -64'; W='weltname Haus_[Basalt] 320 -64'; V='weltname Haus_[NoBasalt] 320 -64'
Z='wesen 6.5 90 7.5 0.6 1.95 256 3 90 4 0.6 1.8 319 9 90 5 0.3 0.3 64\nleben 1 6 20\nleben 2 20 20\nleben 3 5 5'
L='spieler Zoe Buddy Anna Max Ferne\nrolle 0 1 2\nrolle 1 0 0\nrolle 2 2 1\nrolle 3 3 3'
echo "== Own Name: aus eigener Sicht nichts, von hinten, von vorn"; neu ownname
lauf "warte 4500\nspielt 1\n$N\n$O\n$L\nlaufe 500\nbild testdaten/i0.ppm\nansicht 1 4\nansichtsoll 1\nlaufe 500\nbild testdaten/i1.ppm\nansicht 2 -4\nansichtsoll 2\nlaufe 500\nbild testdaten/i2.ppm"; png i0 i1 i2
farbe i0 FFFFFF nein "eigene Sicht"; farbe i1 FFFFFF ja "von hinten"; farbe i2 FFFFFF ja "von vorn"; nicht log.txt abgeschaltet
echo "== Own Name: Freelook und Freecam, Rahmen, Schild"; neu ownname,freelook,freecam
lauf "warte 4500\nspielt 1\n$N\n$O\n$L\nansicht 0 4\nlaufe 500\nbild testdaten/i13.ppm\nrunter 56\nlaufe 500\nansichtsoll 1\nbild testdaten/i14.ppm\nhoch 56\nlaufe 700\nrunter 47\nlaufe 200\nhoch 47\nlaufe 500\nansichtsoll 1\nbild testdaten/i15.ppm"
neu ownname '{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"ownname":{"an":true,"art":1,"farbe":16766026}}}'; lauf "warte 4500\nspielt 1\n$N\n$O\n$L\nansicht 1 4\nansichtsoll 1\nlaufe 500\nbild testdaten/i16.ppm"
neu ownname '{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"ownname":{"an":true,"art":2,"farbe":5213951}}}'; lauf "warte 4500\nspielt 1\n$N\n$O\n$L\nansicht 1 4\nansichtsoll 1\nlaufe 500\nbild testdaten/i17.ppm"; png i13 i14 i15 i16 i17
farbe i13 FFFFFF nein "eigene Sicht"; farbe i14 FFFFFF ja "Freelook"; farbe i15 FFFFFF ja "Freecam"; farbe i16 FFD44A ja "Rahmen"; farbe i17 4F8EFF ja "Schild"; nicht log.txt abgeschaltet
echo "== Health: fremder Server erlaubt, mit [nobasalt] gesperrt"; neu health
lauf "warte 4500\nspielt 1\n$V\n$O\n$Z\nlaufe 500\nbild testdaten/i3.ppm\n$N\nlaufe 1500\nbild testdaten/i4.ppm\nlaufe 6000\nbild testdaten/i5.ppm\nansicht 1 4\nansichtsoll 1\nlaufe 500\nbild testdaten/i6.ppm"; png i3 i4 i5 i6
farbe i3 EF4444 nein "gesperrt"; farbe i5 EF4444 ja "wenig Leben rot"; farbe i5 5FD35F ja "voll grün"; soll log.txt "Health gesperrt"; soll log.txt "Health erlaubt"; nicht log.txt abgeschaltet
echo "== Health: eigene Farben"; neu health '{"teile":{"fps":{"an":false},"health":{"an":true,"nachLeben":false,"farbe":15485081}}}'
lauf "warte 4500\nspielt 1\n$N\n$O\n$Z\nlaufe 1500\nbild testdaten/i20.ppm"; png i20; farbe i20 EC4899 ja "eine Farbe"; farbe i20 5FD35F nein "kein Grün"
neu health '{"teile":{"fps":{"an":false},"health":{"an":true,"voll":5213951}}}'
lauf "warte 4500\nspielt 1\n$N\n$O\n$Z\nlaufe 1500\nbild testdaten/i21.ppm"; farbe i21 4F8EFF ja "voll in eigener Farbe"; farbe i21 EF4444 ja "wenig Leben bleibt rot"
echo "== Hitboxes mit [basalt]"; neu hitboxes
lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nlaufe 500\nbild testdaten/i7.ppm"; farbe i7 FFFFFF ja "Kästen"
echo "== Hitboxes ohne Gegenstände, Health an: Einstellungen gelten je Modul"; neu '' '{"teile":{"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false},"hitboxes":{"an":true,"weite":8,"eigene":false},"health":{"an":true,"weite":64,"mobs":false}}}'
lauf "warte 4500\nspielt 1\n$W\n$O\nwesen 6.5 90 -9.5 0.6 1.95 256\nleben 1 6 20\nlaufe 500\nbild testdaten/i8.ppm"; farbe i8 FFFFFF nein "zu weit für Hitboxes"; farbe i8 EF4444 nein "Mobs bei Health aus"
echo "== Player List: Farben je Rolle, auch nach dem Weggehen"; neu playerlist
lauf "warte 4500\nspielt 1\n$N\n$O\n$Z\n$L\nrunter 09\nlaufe 600\nbild testdaten/i9.ppm\nwesen weg\nlaufe 600\nbild testdaten/i10.ppm"; png i9 i10
for b in i9 i10; do farbe $b FFD84A ja "Operator gelb"; farbe $b 00B9E8 ja "Custom blau"; farbe $b A6A3A0 ja "Visitor grau"; done; nicht log.txt abgeschaltet
echo "== Fehler: nur das eigene Teil fällt aus"
neu health,hitboxes; lauf "warte 4500\nspielt 1\n$W\n$O\n$Z\nleben kaputt\nlaufe 3000\nbild testdaten/i11.ppm"; farbe i11 FFFFFF ja "Hitboxes laufen weiter"; soll log.txt "Teil health abgeschaltet"; nicht log.txt "Teil hitboxes abgeschaltet"
neu ownname,playerlist; lauf "warte 4500\nspielt 1\n$N\n$O\n$L\nansicht 1 4\nansichtsoll 1\nrolle kaputt\nrunter 09\nlaufe 3000\nbild testdaten/i12.ppm"; png i12; soll log.txt "Teil ownname abgeschaltet"; nicht log.txt "Teil playerlist abgeschaltet"
echo "== Name für den Launcher, ohne Own Name und Player List"; neu; mkdir -p "$D/Users/77/games/com.mojang/minecraftpe"; echo "a:1" > "$D/Users/77/games/com.mojang/minecraftpe/options.txt"
lauf "warte 4500\nspielt 1\n$N\n$O\n$L\nlaufe 3000"; soll spielername.json '"77": "Buddy"'; nicht log.txt abgeschaltet
echo "== Einstellungsseiten"; neu ownname,health,togglekeys
lauf "warte 4500\ntaste A1\nwarte 400\nlinks 1250 256\ntext name\nwarte 300\nrechts 700 380\nwarte 400\nbild testdaten/j1.ppm\ntaste 1B"; lauf "warte 4500\ntaste A1\nwarte 400\nlinks 1250 256\ntext health\nwarte 300\nrechts 700 380\nwarte 400\nbild testdaten/j2.ppm"; lauf "warte 4500\ntaste A1\nwarte 400\nlinks 1250 256\ntext toggle\nwarte 300\nrechts 700 380\nwarte 400\nbild testdaten/j3.ppm"; lauf "warte 4500\ntaste A1\nwarte 400\nlinks 1250 256\ntext player~list\nwarte 300\nrechts 700 380\nwarte 400\nbild testdaten/j4.ppm"; png j1 j2 j3 j4
[ $F = 0 ] && echo "NAMEN BESTANDEN" || { echo "NAMEN FEHLERHAFT"; tail -25 "$D/log.txt"; }
exit $F
