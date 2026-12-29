#!/bin/bash
# Animationen und Töne des Menüs: Zwischenbilder beim Umschalten, Schalter „Animations“ und „Sounds“ wirken
cd "$(dirname "$0")/../build" || exit 1
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen
D="$PWD/testdaten/bewegung"; rm -rf "${D:?}"; mkdir -p "$D"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
lauf() { rm -f "$D"/ton-*.wav; echo "{\"aussehen\":{\"bewegung\":$1,\"klang\":$2}}" > "$D/einstellungen.json"
  printf "warte 4500\ntaste A1\nwarte 900\nbild testdaten/$3a.ppm\nlinks 750 370\nbild testdaten/$3b.ppm\nwarte 700\nbild testdaten/$3c.ppm\ndruck 500 500\nlos 500 500\nbild testdaten/$3d.ppm\nwarte 600\nbild testdaten/$3e.ppm\ntaste 1B\nwarte 500\n" > testdaten/skript.txt
  ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
lauf true true x; N=$(ls "$D" | grep -c '^ton-'); cp "$D"/ton-*.wav testdaten/ 2>/dev/null
[ "$N" -ge 3 ] && echo "   ok: $N verschiedene Töne" || { echo "   FEHLER: nur $N Töne"; F=1; }
grep -q "Minecrafts Klick$" "$D/log.txt" && echo "   ok: Klick aus dem Spiel" || { echo "   FEHLER: Klick nicht gelesen"; F=1; }
BASALT_PACKS="$JAVACLIENT_TESTORDNER" lauf true true z; ls "$D"/ton-*.wav > /dev/null && grep -q "eigene Töne" "$D/log.txt" && echo "   ok: ohne die Datei eigene Töne" || { echo "   FEHLER: kein Ersatz"; F=1; }
lauf false false y; N=$(ls "$D" | grep -c '^ton-'); [ "$N" = 0 ] && echo "   ok: Sounds aus = kein Ton" || { echo "   FEHLER: $N Töne trotz aus"; F=1; }
python - <<'P' || F=1
import glob,struct,wave
from PIL import Image,ImageChops
F=0
def soll(ok,n):
    global F; print("   %s: %s"%("ok" if ok else "FEHLER",n)); F|=not ok
for f in sorted(glob.glob("testdaten/ton-*.wav")):
    w=wave.open(f); d=struct.unpack("<%dh"%w.getnframes(),w.readframes(w.getnframes())); soll(300<max(map(abs,d))<16500 and w.getnframes()/w.getframerate()<.5 and d[-1]==0,"%s: %.2f s, Spitze %d"%(f[-9:],w.getnframes()/w.getframerate(),max(map(abs,d))))
b={k:Image.open("testdaten/%s.ppm"%k).convert("RGB") for k in ("xb","xc","xd","xe","yb","yc","yd","ye")}
def anders(a,c): return ImageChops.difference(b[a],b[c]).crop((560,300,1470,820)).point(lambda v:255 if v>6 else 0).convert("L").histogram()[255]
soll(anders("xd","xe")>500,"Seitenwechsel bewegt sich")
soll(anders("yd","ye")<50,"Animations aus: Seite gleich da")
raise SystemExit(F)
P
[ $F = 0 ] && echo "BEWEGUNG BESTANDEN" || { echo "BEWEGUNG FEHLERHAFT"; tail -8 "$D/log.txt"; }
exit $F
