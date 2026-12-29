#!/bin/bash
# Effekte nur als Symbole in Feldern; Minecrafts eigene Symbole ausblenden (Wunsch landet im Pack)
cd "$(dirname "$0")/../build" || exit 1
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen
D="$PWD/testdaten/effekte-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
# ein <Symbole> <Modul an>
ein() { echo "{\"teile\":{\"fps\":{\"an\":false},\"cps\":{\"an\":false},\"keystrokes\":{\"an\":false},\"coordinates\":{\"an\":false},\"effects\":{\"an\":$2,\"bilder\":$1}}}" > "$D/einstellungen.json"; }
lauf() { printf "warte 4500\nspielt 1\nort 5.5 90 10.5 200 plains\nwirkt $2\nlaufe 1500\nbild testdaten/$1.ppm\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
pack() { grep -q "\"\$basalt_ohne_effekte\": $1" "$M/ui/_global_variables.json" && python -c "import json,sys;json.load(open(sys.argv[1],encoding='utf-8'))" "$(cygpath -m "$M/ui/_global_variables.json")" && echo "   ok: Pack $1" || { echo "   FEHLER: Pack nicht $1"; F=1; }; }
ein true true; lauf w1 "5 38 12"; pack true
ein false true; lauf w2 "5 38 12"; pack true
ein true true; lauf w3 "23"
ein true false; lauf w4 "5"; pack false
python - <<'P' || F=1
from PIL import Image,ImageChops
b=[Image.open("testdaten/w%d.ppm"%i).convert("RGB") for i in (1,2,3,4)]
k=[ImageChops.difference(x,Image.new("RGB",x.size,(120,160,210))).getbbox() for x in b]; F=0
g=[(q[2]-q[0],q[3]-q[1]) if q else None for q in k]
def weiss(q): return sum(p==(255,255,255) for p in b[0].crop(q).getdata())
x,y=k[0][:2]
for ok,n in ((abs(g[0][0]-48)<3 and abs(g[0][1]-152)<3,"drei Felder untereinander %s"%(g[0],)),(g[1] and g[1][0]>110,"Text %s"%(g[1],)),(g[2] and abs(g[2][0]-48)<3,"ohne eigenes Symbol trotzdem ein Feld %s"%(g[2],)),(g[3] is None,"Modul aus: nichts zu sehen"),
  (weiss((x+24,y+2,x+46,y+20))>weiss((x+24,y+54,x+46,y+72))+20,"Stufe II oben rechts, bei Stufe I nichts"),(all(weiss((x+4,y+52*i+28,x+44,y+52*i+46))>15 for i in range(3)),"Zeit unten in jedem Feld")): print("   %s: %s"%("ok" if ok else "FEHLER",n)); F|=not ok
o=Image.new("RGB",(900,630),(120,160,210)); o.paste(b[0].crop(k[0]).resize((192,608),0),(10,10)); q=b[1].crop(k[1]); o.paste(q.resize((q.width*2,q.height*2),0),(250,10)); o.save("testdaten/w.png")
raise SystemExit(F)
P
[ $F = 0 ] && echo "EFFEKTE BESTANDEN" || { echo "EFFEKTE FEHLERHAFT"; tail -15 "$D/log.txt"; }
exit $F
