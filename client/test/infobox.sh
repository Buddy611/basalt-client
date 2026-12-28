#!/bin/bash
# Info Box (Block, Werkzeug, Wesen, Herzen), Own Name hinter Blöcken und aus der Ferne, Menüseite Texture Packs
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/infobox"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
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
O='ort 5.5 90 10.5 200 plains'; N='weltname Meine_Welt 320 -64'
L='spieler Zoe Buddy Anna Max Ferne\nrolle 0 1 2\nrolle 1 0 0\nrolle 2 2 1'
AUS='"fps":{"an":false},"cps":{"an":false},"keystrokes":{"an":false},"coordinates":{"an":false}'
I="{\"teile\":{$AUS,\"infobox\":{\"an\":true}}}"
A="warte 4500\nspielt 1\n$N\n$O\n$L\n"
echo "== Block mit Werkzeug: richtig, leer, falsch, ohne Umweg"; neu '' "$I"
lauf "${A}hand diamond_pickaxe\nzeigt 4 90 8 1 1\nlaufe 1500\nbild testdaten/b1.ppm\nhand leer\nlaufe 800\nbild testdaten/b2.ppm\nzeigt weg\nlaufe 600\nbild testdaten/b3.ppm"; png b1 b2 b3
farbe b1 5FD35F ja "Werkzeug passt"; farbe b2 EF4444 ja "leere Hand"; farbe b3 6E7BFF nein "nichts angesehen"; nicht log.txt abgeschaltet
lauf "${A}blockart dirt\nhand diamond_pickaxe\nzeigt 4 90 8 1 1\nlaufe 1500\nbild testdaten/b20.ppm\nhand iron_shovel\nlaufe 800\nbild testdaten/b21.ppm"; png b20 b21
farbe b20 FFB03A ja "falsches Werkzeug, fällt trotzdem"; farbe b21 5FD35F ja "Schaufel passt"
echo "== Wesen: Mob mit Herzen, viel Leben, Spieler mit Namen"
W='wesen 6.1 90 8.8 0.6 1.95'
lauf "${A}$W 256\nwer 1 zombie\nleben 1 13 20\nschlagbar 1\nlaufe 1500\nbild testdaten/b4.ppm"
lauf "${A}$W 256\nwer 1 warden\nleben 1 412 500\nschlagbar 1\nlaufe 1500\nbild testdaten/b5.ppm"
lauf "${A}$W 319\nwer 1 player\nleben 1 20 20\nschlagbar 1\nlaufe 1500\nbild testdaten/b6.ppm"
lauf "${A}$W 61\nwer 1 armor_stand\nschlagbar 1\nlaufe 1500\nbild testdaten/b7.ppm"; png b4 b5 b6 b7
for b in b4 b5 b6 b7; do farbe $b 6E7BFF ja "Feld da ($b)"; done; nicht log.txt abgeschaltet
echo "== Einzelne Teile kaputt: Leben über den Köpfen läuft weiter"; neu health,infobox
lauf "${A}$W 256\nwer kaputt\nleben 1 13 20\nschlagbar 1\nlaufe 2500\nbild testdaten/b8.ppm"; farbe b8 6E7BFF ja "ohne Namen: Mob"; nicht log.txt abgeschaltet
png b8
echo "== Anfangs aus"; neu health; lauf "${A}zeigt 4 90 8 1 1\nlaufe 800\nbild testdaten/b10.ppm"; farbe b10 6E7BFF nein "kein Feld"
echo "== Menü: Einstellungen und Seite Texture Packs"; neu health
lauf "warte 4500\ntaste A1\nwarte 400\nlinks 504 530\nwarte 400\nbild testdaten/b11.ppm\nlinks 504 440\nwarte 400\nbild testdaten/b12.ppm\nlinks 1250 256\ntext info~box\nwarte 300\nrechts 700 380\nwarte 400\nbild testdaten/b13.ppm\ntaste 1B\nwarte 300"; png b11 b12 b13
echo "== HUD-Editor und Position"; neu infobox
lauf "${A}spielt 0\ntaste A1\nwarte 400\nlinks 830 256\nwarte 600\nbild testdaten/b14.ppm"; png b14; farbe b14 6E7BFF ja "Beispiel im HUD-Editor"
echo "== Name aus der Ferne: kleiner statt gleich groß"; neu ownname
lauf "${A}wesen 60 90 60 0.6 1.95 256\nansicht 1 4\nansichtsoll 1\nlaufe 600\nbild testdaten/b15.ppm\nansicht 1 16\nlaufe 600\nbild testdaten/b16.ppm"; png b15 b16
farbe b15 FFFFFF ja "nah"; python - <<'P' || F=1
from PIL import Image
def breit(n):
    b=Image.open(f"testdaten/{n}.ppm").convert("RGB"); x=[i%b.width for i,p in enumerate(b.get_flattened_data()) if min(p)>240]; return max(x)-min(x)+1 if x else 0
a,b=breit("b15"),breit("b16"); ok=b and 3<a/b<5; print(f"   {'ok' if ok else 'FEHLER'}: viermal so weit, Breite {a} und {b}"); raise SystemExit(not ok)
P
echo "== Name hinter einer Wand versteckt, davor nicht"; neu ownname
H="${A}ort 5.5 68 10.5 200 plains\nwesen 60 90 60 0.6 1.95 256\nhaus 1\n"
lauf "${H}ansicht 1 30\nansichtsoll 1\nlaufe 800\nbild testdaten/b17.ppm"; lauf "${H}ansicht 1 3\nansichtsoll 1\nlaufe 800\nbild testdaten/b18.ppm"; png b17 b18
farbe b17 FFFFFF nein "Wand dazwischen"; farbe b18 FFFFFF ja "freie Sicht"
[ $F = 0 ] && echo "INFOBOX BESTANDEN" || { echo "INFOBOX FEHLERHAFT"; tail -25 "$D/log.txt"; }
exit $F
