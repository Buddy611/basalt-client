#!/bin/bash
# Profile: aktivieren, automatisch speichern, Minecraft-Einstellungen über einen Neustart hinweg (mit dem echten Helfer, ohne Minecraft)
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/profile-$(date +%H%M%S)"; L="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$L" "$M"
export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; U=b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10; F=0
cp -r ../../pack/build/basalt_client/. "$M/"; echo "[{\"pack_id\":\"$U\",\"version\":[1,0,0]}]" > "$L/global_resource_packs.json"
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
opt() { printf "mp_username:Ich\r\ngfx_gamma:$1\r\nkeyboard_type_0_key.chat:84\r\nlast_xuid:5\r\n" > "$L/options.txt"; }
lauf() { printf "warte 4500\ntaste A1\nwarte 400\n$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep FEHLER testdaten/aus.txt && F=1; sleep 4; }
# Name, aktiv, dann je Profil Name=Thema/Gamma/FPS an, am Ende Gamma in options.txt
pruefe() { python - "$(cygpath -m "$D")" "$@" <<'P' || F=1
import json,sys
d,was,aktiv,soll,gamma=sys.argv[1:6]
w=json.load(open(d+"/profile.json",encoding="utf-8"))
ist=" ".join(f"{p['name']}={p['client']['aussehen']['thema']}/{p['minecraft'].get('gfx_gamma')}/{int(p['client']['teile']['fps']['an'])}" for p in w["liste"])
o=open(d+"/Users/1/games/com.mojang/minecraftpe/options.txt").read(); g=o.split("gfx_gamma:")[1].split()[0]
ok=(w["aktiv"],ist,g)==(aktiv,soll,gamma) and "Ich" in o and "xuid" not in json.dumps(w)
print("   ok:" if ok else "   FEHLER",was,"" if ok else f": aktiv {w['aktiv']!r}, {ist}, options {g}"); sys.exit(not ok)
P
}
CLIENT='links 504 440\nwarte 300\n'; PROFILE='links 504 616\nwarte 300\n'; THEMA="${CLIENT}links 800 380\nwarte 300\n"; EINS='links 700 453\nwarte 500\n'; ZWEI='links 1130 453\nwarte 500\n'
opt 1
lauf "${PROFILE}links 800 365\nwarte 300\ntext A\ntaste 0D\nwarte 300\n${THEMA}links 900 461\nwarte 1500\n${PROFILE}links 800 365\nwarte 300\ntext B\ntaste 0D\nwarte 300\n${THEMA}links 900 501\nwarte 300\nlinks 504 270\nwarte 300\nlinks 720 380\nwarte 1500\n${PROFILE}maus 1800 900\nbild testdaten/p1.ppm\n$ZWEI\nwarte 2500\nbild testdaten/p2.ppm"
cat "$D/profile.json" | tr -d '\n' | grep -o '"aktiv": *"[^"]*"'
python - "$(cygpath -m "$D")" <<'P'
import json,sys
w=json.load(open(sys.argv[1]+"/profile.json",encoding="utf-8"))
for p in w["liste"]: print("  ",p["name"],p["client"]["aussehen"]["thema"],p["minecraft"],{k:v["an"] for k,v in p["client"]["teile"].items() if "an" in v})
P
A=$(python -c "import json,sys;print({p['name']:p['client']['aussehen']['thema'] for p in json.load(open(sys.argv[1],encoding='utf-8'))['liste']})" "$(cygpath -m "$D/profile.json")"); echo "   $A"
tA=$(python -c "import sys;print(eval(sys.argv[1])['A'])" "$A"); tB=$(python -c "import sys;print(eval(sys.argv[1])['B'])" "$A"); [ "$tA" != "$tB" ] || { echo "   FEHLER: gleiche Farbe"; F=1; }
pruefe "angelegt, geändert, A wieder an" A "B=$tB/1/0 A=$tA/1/1" 1
opt 0.5; lauf "${PROFILE}$EINS\nwarte 2500\nbild testdaten/p3.ppm"     # in Minecraft geändert (A), dann B
pruefe "B an, Helfer trägt B ein, A behält 0.5" B "B=$tB/1/0 A=$tA/0.5/1" 1
lauf "${PROFILE}$ZWEI"; pruefe "zurück zu A mit allen Änderungen" A "B=$tB/1/0 A=$tA/0.5/1" 0.5
lauf "${PROFILE}$EINS$ZWEI"; pruefe "hin und zurück ohne Neustart" A "B=$tB/1/0 A=$tA/0.5/1" 0.5
lauf "${PROFILE}$ZWEI"; pruefe "ausgeschaltet" "" "B=$tB/1/0 A=$tA/0.5/1" 0.5
lauf "${CLIENT}links 800 380\nwarte 300\nlinks 620 257\nwarte 300\nlinks 504 270\nwarte 300\nlinks 720 380\nwarte 1500"; pruefe "ohne Profil ändert sich keins" "" "B=$tB/1/0 A=$tA/0.5/1" 0.5
lauf "${PROFILE}links 800 365\nwarte 300\ntext Mein~langes~Profil~zum~Bauen~und~Kaempfen~am~Abend\nwarte 200\nbild testdaten/p5.ppm\ntaste 0D\nwarte 1500\nbild testdaten/p6.ppm"
grep -q '"name": "Mein langes Profil zum Bauen und"' "$D/profile.json" && echo "   ok: Name mit 32 Zeichen" || { echo "   FEHLER: langer Name"; F=1; }
[ $F = 0 ] && echo "PROFILE BESTANDEN" || { echo "PROFILE FEHLERHAFT"; cat "$D/log.txt" | tail -30; }
exit $F
