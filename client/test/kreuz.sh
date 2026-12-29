#!/bin/bash
# Crosshair: durchsichtig (kehrt um, was dahinter ist) und eigene Farbe, solange man jemanden treffen kann
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/kreuz"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
python -c "
b=b''.join(bytes((120,160,210,255) if y<540 else (70,110,60,255))*1920 for y in range(1080)); open('testdaten/land.rgba','wb').write(b)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; echo "{\"teile\":{\"fps\":{\"an\":false},\"cps\":{\"an\":false},\"keystrokes\":{\"an\":false},\"coordinates\":{\"an\":false},\"crosshair\":{\"an\":true,\"groesse\":8$1}}}" > "$D/einstellungen.json"; }
lauf() { printf "warte 4500\nkreuz an\n$1\n" > testdaten/skript_k.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript_k.txt > testdaten/aus_k.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus_k.txt; grep -qE "FEHLER|unbekannt" testdaten/aus_k.txt && F=1; }
soll() { if grep -q "$1" "$D/log.txt"; then echo "   ok: $1"; else echo "   FEHLT: $1"; F=1; fi; }
nicht() { if grep -q "$1" "$D/log.txt"; then echo "   FEHLER: $1"; F=1; else echo "   ok: kein $1"; fi; }
# Farbe im senkrechten Balken über und unter der Mitte: punkt <bild> <RRGGBB> <art durch|voll> <Deckkraft> <Text>
punkt() { python - "$@" <<'P' || F=1
import sys
from PIL import Image
sys.stdout.reconfigure(encoding="utf-8")
b,f,art,d,t=sys.argv[1:]; c=[int(f[i:i+2],16)/255 for i in (0,2,4)]; d=float(d); s=max(c)-min(c); im=Image.open(f"testdaten/{b}.ppm").convert("RGB"); gut=True; was=[]
for y,h in ((520,(120,160,210)),(560,(70,110,60))):
    soll=[round(255*((1-d)*w/255+d*(v*(1-w/255*(1-.5*s)) if art=="durch" else v))) for v,w in zip(c,h)]; ist=im.getpixel((960,y)); was.append((ist,soll)); gut&=max(abs(a-e) for a,e in zip(ist,soll))<4
    gut&=im.getpixel((1100,y))==h
print("   %s: %s"%("ok" if gut else "FEHLER",t), "" if gut else was); raise SystemExit(not gut)
P
}
W='weltname Welt 320 -64'; O='ort 5.5 90 10.5 200 plains'; Z='wesen 6.5 90 7.5 0.6 1.95 256'
echo "== Durchsichtig"; neu ',"durchsichtig":true'; lauf "spielt 1\nlaufe 300\nkreuzsoll unser\nbild testdaten/k1.ppm"; punkt k1 FFFFFF durch 1 "weiß kehrt genau um"; nicht abgeschaltet
neu ',"durchsichtig":true,"farbe":15680580,"deckkraft":50'; lauf "spielt 1\nlaufe 300\nbild testdaten/k2.ppm"; punkt k2 EF4444 durch .5 "rot, halbe Deckkraft"
neu ',"farbe":15680580'; lauf "spielt 1\nlaufe 300\nbild testdaten/k3.ppm"; punkt k3 EF4444 voll 1 "Solid wie bisher"
echo "== Trefferfarbe"; neu ',"durchsichtig":true,"treffer":true,"trefferfarbe":1096065'
lauf "spielt 1\n$W\n$O\n$Z\nlaufe 700\nbild testdaten/k4.ppm\nschlagbar 1\nlaufe 400\nbild testdaten/k5.ppm\nschlagbar 0\nlaufe 400\nbild testdaten/k6.ppm\nschlagbar 1\nwesen weg\nlaufe 400\nbild testdaten/k7.ppm"
punkt k4 FFFFFF durch 1 "niemand in Reichweite"; punkt k5 10B981 voll 1 "leuchtet grün"; punkt k6 FFFFFF durch 1 "danach wieder durchsichtig"; punkt k7 FFFFFF durch 1 "Wesen weg"; nicht abgeschaltet
neu ',"durchsichtig":true,"treffer":true,"trefferdurchsichtig":true,"trefferfarbe":15680580'; lauf "spielt 1\n$W\n$O\n$Z\nschlagbar 1\nlaufe 900\nbild testdaten/k8.ppm"; punkt k8 EF4444 durch 1 "auch durchsichtig in eigener Farbe"
neu ',"durchsichtig":true'; lauf "spielt 1\n$W\n$O\n$Z\nschlagbar 1\nlaufe 900\nbild testdaten/k9.ppm"; punkt k9 FFFFFF durch 1 "Schalter aus"
echo "== Gesperrter Server, Gegenstände, Lesefehler"; neu ',"treffer":true'; lauf "spielt 1\nweltname Fremd_[nobasalt] 320 -64\n$O\n$Z\nschlagbar 1\nlaufe 900\nbild testdaten/k10.ppm"; punkt k10 FFFFFF voll 1 "[nobasalt]"; soll "Hit Color gesperrt"
neu ',"treffer":true'; lauf "spielt 1\n$W\n$O\nwesen 6.5 90 7.5 0.6 1.95 64\nschlagbar 1\nlaufe 900\nbild testdaten/k11.ppm"; punkt k11 FFFFFF voll 1 "Gegenstand zählt nicht"
neu ',"treffer":true'; lauf "spielt 1\n$W\n$O\nwesen kaputt\nlaufe 2500\nkreuzsoll unser\nbild testdaten/k12.ppm"; punkt k12 FFFFFF voll 1 "Fadenkreuz bleibt"; soll "Trefferfarbe aus"; nicht "Teil crosshair abgeschaltet"
# Lage aller Punkte einer Farbe: kasten <bild> <RRGGBB> <links oben rechts unten|nichts> <Text>. Minecrafts Bild: 16 x 16, Kreuz von Punkt 3 bis 11, ab abgerundet(Maß / 2 - 8)
kasten() { python - "$@" <<'P' || F=1
import sys
from PIL import Image, ImageChops
sys.stdout.reconfigure(encoding="utf-8")
b,f,soll,t=sys.argv[1:]; im=Image.open(f"testdaten/{b}.ppm").convert("RGB").crop((700,300,1220,780)); d=ImageChops.difference(im,Image.new("RGB",im.size,tuple(int(f[i:i+2],16) for i in (0,2,4)))).convert("L").point(lambda v:255 if v<3 else 0)
k=d.getbbox(); ist="nichts" if not k else "%d %d %d %d"%(k[0]+700,k[1]+300,k[2]+700,k[3]+300); print("   ok:" if ist==soll else "   FEHLER:",t,"" if ist==soll else ist); raise SystemExit(ist!=soll)
P
}
echo "== Genau an Minecrafts Stelle"
E=',"rand":false,"farbe":1096065'; klein() { neu "$1"; sed -i "s/\"groesse\":8/\"groesse\":$2/" "$D/einstellungen.json"; }
klein "$E" 4; lauf "spielt 1\nlaufe 300\nbild testdaten/k16.ppm\nguimass 480 270\nlaufe 100\nbild testdaten/k17.ppm"; kasten k16 10B981 "940 520 976 556" "Größe geschätzt"; kasten k17 10B981 "940 520 976 556" "Größe vom Spiel"
klein "$E" 3; lauf "guimass 640 360\nspielt 1\nlaufe 300\nbild testdaten/k18.ppm"; kasten k18 10B981 "945 525 972 552" "andere GUI-Größe"
echo "== Minecrafts eigenes, nur beim Treffen unsere Farbe"; neu ',"art":0,"treffer":true,"trefferfarbe":1096065'
lauf "guimass 480 270\nspielt 1\n$W\n$O\n$Z\nlaufe 700\nkreuzsoll original\nbild testdaten/k19.ppm\nschlagbar 1\nlaufe 400\nkreuzsoll unser\nbild testdaten/k20.ppm\nschlagbar 0\nlaufe 400\nkreuzsoll original\nbild testdaten/k21.ppm"
kasten k19 10B981 nichts "Minecraft zeichnet selbst"; kasten k20 10B981 "940 520 976 556" "gleiche Form und Stelle in unserer Farbe"; kasten k21 10B981 nichts "danach wieder Minecraft"; nicht abgeschaltet
neu ',"art":0'; lauf "spielt 1\n$W\n$O\n$Z\nschlagbar 1\nlaufe 900\nkreuzsoll original"
echo "== Einstellungen"; neu ',"art":0,"treffer":true'; lauf "spielt 0\ntaste A1\nlaufe 400\nlinks 1250 256\ntext crosshair\nlaufe 300\nrechts 700 380\nlaufe 800\nbild testdaten/k22.ppm"
neu ',"durchsichtig":true,"treffer":true'; lauf "spielt 0\ntaste A1\nlaufe 400\nlinks 1250 256\ntext crosshair\nlaufe 300\nrechts 700 380\nlaufe 800\nbild testdaten/k13.ppm\nlaufe 1200\nbild testdaten/k14.ppm\nmaus 1000 600\nrad -30\nlaufe 700\nbild testdaten/k15.ppm"
[ $F = 0 ] && echo "KREUZ BESTANDEN" || echo "KREUZ FEHLGESCHLAGEN"; exit $F
