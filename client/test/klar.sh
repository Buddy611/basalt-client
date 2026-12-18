#!/bin/bash
# Clear Water und Clear Lava: nur die Weiten von Wasser/Lava ändern sich, alles andere bleibt wie im Spiel
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/klar-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
start() { printf "warte 3500\n$1\nwarte 2000\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
pruefe() { if python - "$(cygpath -m "$M")" "$BASALT_PACKS" "$2" <<'P'
import glob,io,json,os,re,struct,sys
from PIL import Image
m,spiel,was=sys.argv[1:4]
def lies(p):
    b=open(p,"rb").read(); n=struct.unpack_from("<I",b,8)[0]
    for i in range(n):
        o=16+i*256; s,g=struct.unpack_from("<II",b,o+248); yield b[o+1:o+1+b[o]].decode(),b[16+n*256+s:16+n*256+s+g]
packs=sorted((p for p in glob.glob(spiel+"/vanilla*") if re.fullmatch(r"vanilla(_[\d.]+)?",os.path.basename(p))),key=lambda p:[int(x) for x in re.findall(r"\d+",os.path.basename(p))])
orig={}; bild={}; biom={}
for p in packs:
    q=p+"/__brarchive/fogs.brarchive"
    if os.path.exists(q):
        for n,c in lies(q): w=json.loads(re.sub(r"//.*","",c.decode("utf-8-sig"))); orig[w["minecraft:fog_settings"]["description"]["identifier"]]=w
    q=p+"/__brarchive/biomes.brarchive"
    if os.path.exists(q):
        for n,c in lies(q):
            if n.endswith(".client_biome.json"): w=json.loads(re.sub(r"//.*","",c.decode("utf-8-sig"))); biom[w["minecraft:client_biome"]["description"]["identifier"].removeprefix("minecraft:")]=w
    q=p+"/__brarchive/textures/blocks.brarchive"
    if os.path.exists(q):
        for n,c in lies(q): bild[n]=c
soll={"water":(32,256)} if "w" in was else {}
if "l" in was: soll|={"lava":(0,24),"lava_resistance":(4,48)}
erwartet={}; grund=json.loads(json.dumps(orig["minecraft:fog_default"]["minecraft:fog_settings"]["distance"])); eigen=lambda k:k.replace("minecraft:","basalt:")
for k,w in orig.items():
    if not soll: break
    w["minecraft:fog_settings"]["description"]["identifier"]=eigen(k); d=w["minecraft:fog_settings"].setdefault("distance",{})
    for t,(a,b) in soll.items():
        if t not in d and t in grund: d[t]=dict(grund[t])
        if t in d: d[t].update(fog_start=a,fog_end=b,render_distance_type="fixed"); d[t].pop("transition_fog",None)
    erwartet[eigen(k)]=w
ist={}
for f in glob.glob(m+"/fogs/*.json"): w=json.load(open(f,encoding="utf-8")); ist[w["minecraft:fog_settings"]["description"]["identifier"]]=w
rund=lambda w: {k:rund(v) for k,v in w.items()} if isinstance(w,dict) else [rund(v) for v in w] if isinstance(w,list) else round(w,12) if isinstance(w,float) else w
ist,erwartet=rund(ist),rund(erwartet); print("  ",len(ist),"Nebel-Dateien"); assert ist==erwartet,[k for k in erwartet if ist.get(k)!=erwartet[k]][:3]
bi={}
for f in glob.glob(m+"/biomes/*.json"): w=json.load(open(f,encoding="utf-8")); bi[w["minecraft:client_biome"]["description"]["identifier"].removeprefix("minecraft:")]=w
print("  ",len(bi),"Biome"); assert set(bi)==(set(biom) if soll else set())
for k,w in bi.items():
    a=biom[k]["minecraft:client_biome"]["components"]; f=w["minecraft:client_biome"]["components"]["minecraft:fog_appearance"]["fog_identifier"]
    assert f in ist,(k,f); alt=a.get("minecraft:fog_appearance",{}).get("fog_identifier"); assert f==(eigen(alt) if alt in orig else "basalt:fog_default"),(k,alt,f)
    a["minecraft:fog_appearance"]={"fog_identifier":f}; assert rund(w)==rund(biom[k]),k
for n in ("water_still_grey","water_flow_grey"):
    p=f"{m}/textures/blocks/{n}.png"; assert os.path.exists(p)==("w" in was)
    if "w" in was:
        a=Image.open(p).convert("RGBA"); b=Image.open(io.BytesIO(bild[n+".png"])).convert("RGBA"); assert a.size==b.size and a.convert("RGB").tobytes()==b.convert("RGB").tobytes(); assert a.getchannel("A").getextrema()[1]==b.getchannel("A").getextrema()[1]*55//100
P
then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
wunsch() { echo "{\"teile\":{},\"serverSicher\":$3,\"aussehen\":{\"wasser\":$1,\"lava\":$2}}" > "$D/einstellungen.json"; }
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
start; pruefe "anfangs aus" -
wunsch true false false; start; pruefe "nur Wasser" w
wunsch true true false; start; pruefe "Wasser und Lava" wl
rm -r "$M/fogs" "$M/biomes" "$M/klar.txt" "$M/textures/blocks"; wunsch false true false; start; pruefe "neu installiertes Pack, nur Lava" l
wunsch true true true; start; pruefe "Server Safe nimmt beides weg" -
wunsch false false false; start 'taste A1\nwarte 400\nlinks 504 440\nwarte 300\nmaus 1000 600\nrad -12\nwarte 400\nlinks 1226 500\nwarte 300\nlinks 797 620\nwarte 300\nbild testdaten/klar.ppm'; pruefe "beide angeklickt" wl
X="$BASALT_PACKS"; rm -r "$M/klar.txt"; export BASALT_PACKS="$JAVACLIENT_TESTORDNER"; start; export BASALT_PACKS="$X"; pruefe "Spieldateien nicht gefunden: Original bleibt" -
[ $F = 0 ] && echo "KLAR BESTANDEN" || { echo "KLAR FEHLERHAFT"; grep -iE "klar|fehler" "$D/log.txt"; }
exit $F
