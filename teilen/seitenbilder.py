# Bilder für die GitHub-Seite: Menü, Farbthemen, Profile. Hintergrund selbst gerechnet, kein Minecraft
import json,os,random,shutil,subprocess,sys
from PIL import Image,ImageFilter
os.chdir(sys.argv[1]); Z=sys.argv[2]
random.seed(4); k=Image.new("L",(24,14)); k.putdata([random.randint(18,62) for _ in range(24*14)])
g=k.resize((1920,1080),Image.BICUBIC).filter(ImageFilter.GaussianBlur(24)).convert("RGBA"); open("testdaten/seite.rgba","wb").write(g.tobytes())
AN="fps cps keystrokes coordinates zoom armor itemcounter effects waypoints minimap clock togglekeys infobox health ownname food worldmap".split()
def bild(name,aus,skript,profile=None):
    d=os.path.abspath("testdaten/seite-"+name); shutil.rmtree(d,ignore_errors=True); os.makedirs(d+"/Users/1/games/com.mojang/minecraftpe"); open(d+"/Users/1/games/com.mojang/minecraftpe/options.txt","w").write("a:1\n")
    json.dump({"teile":{n:{"an":True} for n in AN}|{"playscreen":{"an":False}},"aussehen":aus},open(d+"/einstellungen.json","w"))
    if profile: json.dump(profile,open(d+"/profile.json","w"))
    s=f"testdaten/seite-{name}.txt"; open(s,"w").write(f"warte 4500\ntaste A1\nwarte 600\n{skript}\nmaus 1900 1060\nwarte 500\nbild testdaten/seite-{name}.ppm\n")
    return name,subprocess.Popen([os.path.abspath("spiel/probebild.exe"),"testdaten/seite.rgba","1920","1080",s],env=dict(os.environ,JAVACLIENT_TESTORDNER=d),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
T={"midnight":0,"forest":0,"amethyst":0,"crimson":0}
import re
for i,a in re.findall(r'\{"(\w+)",\s*"[^"]*",\s*(0x[0-9A-Fa-f]+)',open("../src/client/erzeugt/themen.h",encoding="utf-8").read()): T[i]=int(a,16)
print(T)
c=lambda t,n:{"teile":{q:{"an":q in AN[:n]} for q in AN},"aussehen":{"thema":t,"farbe":T.get(t,0)}}
P={"aktiv":"Survival","liste":[{"name":"Survival","client":c("basalt",9)},{"name":"PvP","client":c("crimson",5)},{"name":"Creative","client":c("forest",3)}]}
l=[bild("menu",{},"")]+[bild(t,{"thema":t,"farbe":T[t]},"") for t in ("midnight","forest","amethyst","crimson")]
for n,p in l[:3]: p.wait(60)
l.append(bild("profiles",{},"links 504 616\nwarte 400",P))
for n,p in l: print(n,p.wait(60))
o=lambda n:Image.open(f"testdaten/seite-{n}.ppm").convert("RGB")
o("menu").crop((395,170,1515,910)).save(Z+"/menu.png")
w=Image.new("RGB",(1130,490))
for i,t in enumerate(("midnight","forest","amethyst","crimson")): w.paste(o(t).crop((415,180,1495,640)).resize((565,241),Image.LANCZOS),(565*(i%2),245*(i//2)+2))
w.save(Z+"/themes.png"); o("profiles").crop((430,190,1470,570)).save(Z+"/profiles.png")
