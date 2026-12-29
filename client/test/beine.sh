#!/bin/bash
# Jump Legs Fix: die Spieler-Datei im Pack ist die des Spiels, nur der Beinschwung rechnet anders. Ob es richtig aussieht, zeigt erst das Spiel
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/beine-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
export BASALT_PACKS="C:\\XboxGames\\Minecraft for Windows\\Content\\data\\resource_packs"  # nur lesen
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
start() { printf "warte 3500\nwarte 2500\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; }
pruefe() { if python - "$(cygpath -m "$M")" "$BASALT_PACKS" "$2" <<'P'
import glob,json,math,os,re,struct,sys
m,spiel,an=sys.argv[1:4]; ziel=m+"/entity/player.entity.json"
if an=="aus": sys.exit(os.path.exists(ziel) or os.path.exists(m+"/beine.txt"))
nr=lambda p:[int(x) for x in re.findall(r"\d+",os.path.basename(p))]
orig=None
for p in sorted((p for p in glob.glob(spiel+"/vanilla*") if re.fullmatch(r"vanilla(_[\d.]+)?",os.path.basename(p))),key=nr):
    q=p+"/__brarchive/entity.brarchive"
    if not os.path.exists(q): continue
    b=open(q,"rb").read(); n=struct.unpack_from("<I",b,8)[0]
    for i in range(n):
        o=16+i*256; s,g=struct.unpack_from("<II",b,o+248); c=b[16+n*256+s:16+n*256+s+g]
        if b'"minecraft:player"' in c:
            w=json.loads(re.sub(r"(?m)^\s*//.*","",c.decode("utf-8-sig")))
            if w["minecraft:client_entity"]["description"]["identifier"]=="minecraft:player": orig=w
neu=json.load(open(ziel,encoding="utf-8")); a=neu["minecraft:client_entity"]["description"]["scripts"]; alt=orig["minecraft:client_entity"]["description"]["scripts"]
schwung=[z for z in a["pre_animation"] if "tcos0 =" in z]; assert len(schwung)==1,schwung
vor=[z for z in a["pre_animation"] if z.startswith("v.basalt_")]; assert len(vor)==4 and a["pre_animation"].index(vor[-1])+1==a["pre_animation"].index(schwung[0])
# Nachrechnen: gleiche Bewegung, einmal rechnet Minecraft richtig, einmal bleibt es beim Springen stehen
def lauf(steht,fps=60,ruhe=False):
    v=dict(t=0.,m=0.,w=0.); mms=mdm=0.; aus=[]
    def py(z): return re.sub(r"query\.(\w+)",r"q['\1']",re.sub(r"query\.position_delta\((\d)\)",r"pd[\1]",z.replace("math.min","min").replace("math.max","max").replace("math.pow","pow").replace("math.sqrt","math.sqrt").replace("!","not ").replace("||"," or ").replace("&&"," and ")))
    s=dict(basalt_tempo=0.,basalt_mehr=0.,basalt_weg=0.,gliding_speed_value=1.)
    for i in range(fps*4):
        dt=1/fps; geht=0. if ruhe else .28; soll=0. if steht and i>fps else min(4*geht,1)
        mms+=(soll-mms)*min(dt*8,1); mdm+=mms*dt*20
        q=dict(is_riding=False,is_gliding=False,is_swimming=False,is_sleeping=False,is_alive=True,delta_time=dt,modified_move_speed=mms,modified_distance_moved=mdm); pd=[geht,0,0]
        for z in vor+schwung:
            name,r=re.match(r"v\.(\w+) = (.*);$",z).groups()
            if "?" in r: c,x,y=re.match(r"\((.*?)\) \? (.*?) : (.*)$",r).groups(); r=f"(({x}) if ({c}) else ({y}))"
            r=re.sub(r"\bv\.(\w+)",r"s['\1']",py(r)).replace("math.cos(","kos(")
            s[name]=eval(r,{"q":q,"pd":pd,"s":s,"math":math,"min":min,"max":max,"kos":lambda x:math.cos(math.radians(x))})
        aus.append(s["tcos0"])
    return aus,mdm
gut,_=lauf(False); fest,_=lauf(True); still,_=lauf(True,ruhe=True); f=60
vanilla=max(abs(x) for x in gut[2*f:]); hoch=max(fest[2*f:])-min(fest[2*f:]); wechsel=lambda l:sum(a*b<0 for a,b in zip(l,l[1:]))
print("   Ausschlag normal %.0f, beim Springen %.0f, Schritte %d/%d"%(vanilla,hoch/2,wechsel(gut[2*f:]),wechsel(fest[2*f:])))
assert hoch/2>.8*vanilla and abs(wechsel(gut[2*f:])-wechsel(fest[2*f:]))<=2 and max(map(abs,still))<1
assert max(abs(x-y) for x,y in zip(fest,fest[1:]))<25,"Ruck"
a["pre_animation"]=[z for z in a["pre_animation"] if z not in vor]; a["initialize"]=[z for z in a["initialize"] if not z.startswith("v.basalt_")]
i=a["pre_animation"].index(schwung[0]); assert "tcos0" in alt["pre_animation"][i]; a["pre_animation"][i]=alt["pre_animation"][i]; assert neu==orig,"sonst verändert"
P
then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
wunsch() { echo "{\"teile\":{},\"aussehen\":{\"beine\":$1}}" > "$D/einstellungen.json"; }
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
start; pruefe "von Anfang an da, sonst wie im Spiel" an
rm -r "$M/entity"; start; pruefe "nach neuer Pack-Installation wieder da" an
wunsch false; start; pruefe "ausgeschaltet weg" aus
wunsch true; BASALT_PACKS="$JAVACLIENT_TESTORDNER" start; pruefe "Datei des Spiels nicht gefunden: Original bleibt" aus
[ $F = 0 ] && echo "BEINE BESTANDEN" || { echo "BEINE FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
