#!/bin/bash
# Block Outline: Minecrafts Kasten fällt weg, dafür zeichnet sein eigener Stift die echte Form. Was davorsteht, verdeckt erst die Grafikkarte (nur im Spiel zu sehen)
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/rahmen"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -f testdaten/land.rgba ] || python -c "open('testdaten/land.rgba','wb').write(bytes((120,160,210,255))*1920*1080)"
neu() { rm -rf "${D:?}"/*; mkdir -p "$D"; echo "{\"teile\":{\"outline\":{\"an\":$1,\"farbe\":10485504,\"dick\":3$2}}}" > "$D/einstellungen.json"; }
lauf() { printf "$1\n" > testdaten/skript_rahmen.txt; ./spiel/probebild.exe testdaten/land.rgba 1920 1080 testdaten/skript_rahmen.txt 2>/dev/null | tee testdaten/aus_rahmen.txt | grep -E "ok:|FEHLER|unbekannt" | sed 's/^/   /'; grep -qE "FEHLER|unbekannt" testdaten/aus_rahmen.txt && F=1; }
O="ort 0.5 90 0.5 0 plains"
echo "== Formen, Farbe, Dicke, Minecrafts Kasten weg"; neu true
lauf "warte 4500\nspielt 1\nneigung 35\n$O\nzeigt 0 89 3 1 1\nlaufe 500\nrahmensoll 0\nstriche testdaten/r1.txt\ntreppe 1\nlaufe 300\nstriche testdaten/r2.txt\nzeigt weg\nlaufe 800\nrahmensoll 1"
grep -q "abgeschaltet" "$D/log.txt" && { echo "   FEHLER: Teil abgeschaltet"; F=1; }
echo "== Blumen: nur die platzierten Viertel"; neu true
B="laufe 400\nstriche testdaten"
lauf "warte 4500\nspielt 1\nneigung 35\n$O\nzeigt 0 89 3 1 1\nbluete pink_petals 1 2\n$B/b1.txt\nbluete wildflowers 1 3\n$B/b2.txt\nbluete leaf_litter 1 0\n$B/b3.txt\nbluete pink_petals 1 1\n$B/b4.txt\nbluete pink_petals 2 2\n$B/b5.txt\nbluete wildflowers 3 2\n$B/b6.txt\nbluete wildflowers 4 1\n$B/b7.txt\nbluete wildflowers 8 1\n$B/b8.txt\nbluete stone 1 2\n$B/b9.txt"
grep -q "abgeschaltet" "$D/log.txt" && { echo "   FEHLER: Teil abgeschaltet"; F=1; }
echo "== Regenbogen"; neu true ',"regenbogen":true'
lauf "warte 4500\nspielt 1\nneigung 35\n$O\nzeigt 0 89 3 1 1\nlaufe 500\nstriche testdaten/r3.txt"
echo "== Ausgeschaltet zeichnet Minecraft seinen Rahmen"; neu false
lauf "warte 4500\nspielt 1\n$O\nzeigt 0 89 3 1 1\nlaufe 500\nrahmensoll 1"
echo "== Hitboxes in der Welt"
box() { rm -rf "${D:?}"/*; mkdir -p "$D"; echo "{\"teile\":{\"hitboxes\":{\"an\":true$1},\"freecam\":{\"an\":true}}}" > "$D/einstellungen.json"; }
W="weltname Fremder_Server 320 -64"; H="ort 5.5 90 10.5 200 plains"
Z="wesen 6.5 90 7.5 0.6 1.8 319 3 90 4 0.9 1.4 256 9 90 5 0.3 0.3 64\nschaut 1 90 0\nschaut 2 0 0"
box ',"players":{"farbe":65280,"dick":4},"mobs":{"farbe":16711935},"items":{"farbe":65535,"dick":1}'
lauf "warte 4500\nspielt 1\n$W\n$H\n$Z\nlaufe 800\nstriche testdaten/h1.txt\nrahmensoll 1\nansicht 2 -4\nansichtsoll 2\nlaufe 500\nstriche testdaten/h2.txt\nansicht 0 0\nansichtsoll 0\nwesen 6.5 60 7.5 0.6 1.8 256\nlaufe 500\nstriche testdaten/h3.txt"
grep -q "abgeschaltet" "$D/log.txt" && { echo "   FEHLER: Teil abgeschaltet"; F=1; }
box ',"mobs":{"an":false},"items":{"an":false},"augen":false,"blick":false'; lauf "warte 4500\nspielt 1\n$W\n$H\n$Z\nlaufe 800\nstriche testdaten/h4.txt"
box ',"durch":true'; lauf "warte 4500\nspielt 1\n$W\n$H\nwesen 6.5 60 7.5 0.6 1.8 256\nlaufe 800\nstriche testdaten/h5.txt\nweltname Meine_[basalt] 320 -64\nlaufe 2500\nstriche testdaten/h6.txt\nweltname Meine_[basalt]_[nobasalt] 320 -64\nlaufe 2500\nstriche testdaten/h7.txt"
box ',"players":{"farbe":65280}'; sed -i 's/"freecam"/"freelook":{"an":true},"freecam"/' "$D/einstellungen.json"
lauf "warte 4500\nspielt 1\nweltname Bau[FreeCam] 320 -64\n$H\nlaufe 700\nstriche testdaten/h8.txt\nrunter 56\nlaufe 500\nstriche testdaten/h9.txt\nhoch 56\nlaufe 900\nstriche testdaten/h10.txt\nrunter 47\nlaufe 200\nhoch 47\nlaufe 600\nstriche testdaten/h11.txt"
box ',"items":{"an":false},"projectiles":{"farbe":65280},"orbs":{"farbe":65535},"other":{"farbe":16711935},"self":{"an":false}'
lauf "warte 4500\nspielt 1\n$W\n$H\nwesen 6.5 90 7.5 0.3 0.3 12582992 4 90 4 0.3 0.3 69 9 90 5 1.4 0.5 90 8 90 8 0.3 0.3 64 4.5 90 7 0.3 0.3 81\nansicht 1 4\nansichtsoll 1\nlaufe 800\nstriche testdaten/h12.txt"
python - <<'P' || F=1
import math
F=0
def soll(ok,t):
    global F; F|=not ok; print("   %s: %s"%("ok" if ok else "FEHLER",t))
def lies(n): return [[float(x) for x in z.split()] for z in open("testdaten/%s.txt"%n)]
def lang(v):
    a=[(v[i]+v[3+i])/2 for i in range(3)]; b=[(v[6+i]+v[9+i])/2 for i in range(3)]; return math.dist(a,b)
def breit(v): return math.dist(v[0:3],v[3:6])/math.hypot(*[(v[i]+v[3+i])/2 for i in range(3)])
a,b,c=lies("r1"),lies("r2"),lies("r3")
soll(len(a)==12 and all(.93<lang(v)<1.05 for v in a),"ganzer Block: 12 Kanten, je 1 lang (%d, %s)"%(len(a),sorted({round(lang(v),2) for v in a})))
kurz=sum(.45<lang(v)<.55 for v in b)
soll(len(b)==18 and kurz==8,"Treppe: 18 Kanten, davon 8 halb lang (%d, %d)"%(len(b),kurz))
soll(all(abs(v[12]-0x9f/255)<.01 and v[13]>.99 and v[14]<.01 and v[15]>.99 for v in a+b),"eingestellte Farbe")
dicke={round(breit(v)*1000,2) for v in a}
soll(max(dicke)-min(dicke)<.1 and min(dicke)>.5,"überall gleich dick (%s)"%sorted(dicke))
def feld(l):
    p=[[(v[i+k]+v[i+k+3])/2 for k in (0,2)] for v in l for i in (0,6)]; return [round(f(q[k] for q in p)-n[k],1) for k in (0,1) for f in (min,max)]
n=[min((v[i+k]+v[i+k+3])/2 for v in a for i in (0,6)) for k in (0,2)]
bl=[lies("b%d"%i) for i in range(1,10)]; f=[feld(l) for l in bl]
soll(f[:4]==[[0,.5,0,.5],[.5,1,0,.5],[.5,1,.5,1],[0,.5,.5,1]],"eine Blüte: Viertel dreht mit der Richtung (%s)"%f[:4])
soll(f[4]==[0,.5,0,1] and len(bl[4])==12,"zwei Blüten: halbes Feld ohne Linie dazwischen (%s, %d)"%(f[4],len(bl[4])))
soll(f[5]==[0,1,0,1] and len(bl[5])==18,"drei Blüten: Winkel (%d Kanten)"%len(bl[5]))
soll(all(x==[0,1,0,1] for x in f[6:]) and [len(x) for x in bl[6:]]==[12]*3,"vier oder mehr Blüten und andere Blöcke: ganzes Feld (%s)"%[len(x) for x in bl[6:]])
soll(len(c)==72 and len({tuple(v[12:15]) for v in c})>6,"Regenbogen: 72 Stücke, %d Farben"%len({tuple(v[12:15]) for v in c}))
h=[None]+[lies("h%d"%i) for i in range(1,8)]
def art(l,*c): return [v for v in l if all(abs(v[12+i]-c[i])<.01 for i in range(3))]
soll([len(art(h[1],*c)) for c in ((0,1,0),(1,0,1),(0,1,1),(1,0,0),(0,0,1))]==[12,12,12,8,2],"je Gruppe eigene Farbe, Augenlinie, Blick (%d Linien)"%len(h[1]))
gr,ro,bl=art(h[1],0,1,0),art(h[1],1,0,0),art(h[1],0,0,1)
soll(abs(breit(gr[0])/breit(art(h[1],0,1,1)[0])-4)<.1,"je Gruppe eigene Dicke")
ecke=lambda v,i:[(v[j+i]+v[j+i+3])/2 for j in (0,1,2)]
r=[ecke(v,6)[j]-ecke(v,0)[j] for v in bl[:1] for j in range(3)]; soll(abs(r[0]+2)<.05 and abs(r[1])<.05 and abs(r[2])<.05,"Blick nach Westen, 2 lang (%s)"%[round(x,2) for x in r])
unten=min(ecke(v,0)[1] for v in gr); soll(any(abs(ecke(v,0)[1]-unten-1.62)<.03 for v in ro),"Augenlinie auf 1,62")
soll(len(art(h[2],0,1,0))==24,"von vorn (F5) alle und der eigene (%d)"%len(art(h[2],0,1,0)))
soll(not h[3],"hinter Blöcken nichts"); soll(len(h[4])==12,"Mobs, Gegenstände, Augen, Blick ausgeschaltet (%d)"%len(h[4]))
soll(not h[5],"Through Blocks auf fremdem Server gesperrt"); soll(len(h[6])>8 and all(math.dist(ecke(v,0),(0,0,0))<.5 for v in h[6]),"mit [basalt] durch Blöcke, vor allem anderen (%d)"%len(h[6])); soll(not h[7],"[nobasalt] sperrt")
f=[len(art(lies("h%d"%i),0,1,0)) for i in (8,9,10,11)]; soll(f==[0,12,0,12],"eigener Kasten: eigene Sicht nein, Freelook ja, danach nein, Freecam ja (%s)"%f)
h12=lies("h12"); f=[len(art(h12,*c)) for c in ((0,1,0),(0,1,1),(1,0,1),(1,1,1))]; soll(f==[24,12,12,0],"Pfeil und Schneeball, Erfahrung, Boot je eigene Gruppe, Items und Self aus (%s)"%f)
raise SystemExit(F)
P
[ $F = 0 ] && echo "RAHMEN BESTANDEN" || echo "RAHMEN FEHLGESCHLAGEN"; exit $F
