#!/bin/bash
# Low Fire und Low Shield: Dateien im Pack entstehen, überleben eine Neuinstallation und verschwinden wieder
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/niedrig-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen: Feuer aus dem eigenen Spiel
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
start() { printf "warte 3500\n$1\nwarte 2500\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
pruefe() { if python - "$(cygpath -m "$M")" "$2" <<'P'
import json,os,sys
from PIL import Image
m,an=sys.argv[1],sys.argv[2]=="an"; namen=("fire_0","fire_1","soul_fire_0","soul_fire_1"); s=m+"/animations/basalt_shield.animation.json"
if not an: sys.exit(any(os.path.exists(f"{m}/textures/blocks/{n}.png") for n in namen) or os.path.exists(s))
for n in namen:
    b=Image.open(f"{m}/textures/blocks/{n}.png").convert("RGBA"); assert b.size==(16,512),b.size; a=b.getchannel("A")
    for i in range(32): assert a.crop((0,i*16,16,i*16+9)).getbbox() is None,(n,i)
    assert a.getbbox(),n
w=json.load(open(s))["animations"]; assert len(w)==2 and all("- 5.0" in json.dumps(v) for v in w.values())
P
then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
wunsch() { echo "{\"teile\":{},\"aussehen\":{\"feuer\":$1,\"schild\":$1}}" > "$D/einstellungen.json"; }
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
start; pruefe "anfangs aus" aus
wunsch true; start; pruefe "an" an
rm -r "$M/textures/blocks" "$M/animations"; start; pruefe "nach neuer Pack-Installation wieder da" an
wunsch false; start; pruefe "wieder aus" aus
start 'taste A1\nwarte 400\nlinks 504 440\nwarte 300\nlinks 1200 740\nwarte 300\nmaus 1000 600\nrad -9\nwarte 300\nlinks 780 500\nwarte 300\nbild testdaten/niedrig.ppm'; pruefe "beide angeklickt" an
rm -r "$M/textures/blocks"; BASALT_PACKS="$JAVACLIENT_TESTORDNER" ; wunsch true; start; python -c "import os,sys;sys.exit(os.path.exists(sys.argv[1]))" "$(cygpath -m "$M/textures/blocks/fire_0.png")" && grep -q "Bilder nicht erzeugt" "$D/log.txt" && echo "   ok: Feuer nicht gefunden, Original bleibt" || { echo "   FEHLER: ohne Spielbilder"; F=1; }
[ $F = 0 ] && echo "NIEDRIG BESTANDEN" || { echo "NIEDRIG FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
