#!/bin/bash
# NUR=1: ohne die Tests der einzelnen Module (die laufen mit parallel.sh nebeneinander)
# Ganzer Ablauf mit den Ersatzprogrammen: Lader + Client + Absturzschutz + Menü (ohne Minecraft)
cd "$(dirname "$0")/../build" || exit 1
rm -rf testdaten/einzel testdaten/ablauf && mkdir -p testdaten/einzel testdaten/ablauf
./tests.exe "$(cygpath -w "$PWD/testdaten/einzel")" || exit 1
D="$PWD/testdaten/ablauf"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"
head -c 921600 /dev/zero | tr '\0' '\200' > testdaten/grau.rgba
F=0
lauf() { printf "warte $1\n$2\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/grau.rgba 640 360 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; local r=$?; grep -E "FEHLER|ok:" testdaten/aus.txt; grep -q FEHLER testdaten/aus.txt && F=1; echo "-- $1 ms -> $r"; }
soll() { if grep -q "$2" "$D/$1"; then echo "   ok: $2"; else echo "   FEHLT in $1: $2"; F=1; fi; }
neu() { rm -rf "${D:?}"/*; echo "{\"teile\":{},\"entwickler\":{\"kaputt\":{$1}}}" > "$D/einstellungen.json"; echo "== $1"; }
zeig() { python -c "import json,sys;d=json.load(open(sys.argv[1],encoding='utf-8'));print('   '+' '.join(k+'='+v['zustand'] for k,v in d.items()))" "$D/status.json"; }
neu; lauf 4000; soll log.txt "Basalt Client startet"; soll log.txt "Teil menue: an"; [ -f "$D/beendet.txt" ] && echo "   ok: sauber beendet" || F=1
lauf 4500 crash; soll zustand.json '"abgestuerzt"'
lauf 4500 hart;  soll log.txt "(1 in Folge)"
lauf 4500 hart;  soll log.txt "(2 in Folge)"; soll log.txt "Stufe nur-kern"; zeig
lauf 4000;       soll log.txt "(3 in Folge)"; soll log.txt "Stufe ohne-client"
neu; lauf 5000 'gi 100 50 120 1 87\ngisoll 100 50 120 1 87\ntaste A1\nwarte 300\ngi 150 70 240 1 87\ngisoll 100 50 120 0 0\ngi 160 80 240 2 27\ngisoll 100 50 120 0 0\ntaste 1B\nwarte 50\ngisoll 100 50 120 0 0\ngi 165 80 240 2 27\ngisoll 105 50 120 0 0\ngi 165 80 240 0 0\ngisoll 105 50 120 0 0\ngi 170 85 360 1 87\ngisoll 110 55 240 1 87'; soll log.txt "alte Fassung ja, neue Fassung ja"
neu; lauf 4500 'spielt 1\nrunter 43\nwarte 900\nsicht 16.43\nrad 1\nwarte 900\nsicht 13.72\nspielbekam 1\nhoch 43\nwarte 900\nsicht 60\nspielbekam 0\nrad 1\nspielbekam 1\nspielt 0\nrunter 43\nwarte 600\nsicht 60\nhell 0.5'; soll log.txt "Teil zoom: an"
rm -rf "${D:?}"/*; echo '{"teile":{"zoom":{"an":true,"halten":false,"weich":false,"zoomtaste":6},"fullbright":{"an":true,"taste":72}}}' > "$D/einstellungen.json"; echo "== Zoom umschalten, Hotkey"
lauf 4500 'spielt 1\nhell 25\ntaste 48\nwarte 100\nhell 0.5\nxmaus 2\nwarte 100\nsicht 16.43\nxmaus 2\nwarte 100\nsicht 60'
rm -rf "${D:?}"/*; echo '{"serverSicher":true,"teile":{"fullbright":{"an":true,"taste":72}}}' > "$D/einstellungen.json"; echo "== Server Safe"
lauf 4500 'spielt 1\nhell 0.5\ntaste 48\nwarte 100\nhell 0.5'
neu '"zoom":"pruefung","fullbright":"fehler"'; lauf 4500 'spielt 1\nrunter 43\nwarte 600\nsicht 60\nhell 0.5'; zeig
neu; lauf 4500 'ort 12.7 64 -8.3 179 plains\nbiomort 12 64 -9\nort -1200.5 -59 30000.2 -91 minecraft:extreme_hills_plus_trees\nbiomort -1201 -59 30000\nort weg\nwarte 300'; soll log.txt "Teil coordinates: an"; zeig
neu; lauf 4500 'spielt 1\nort kaputt\nwarte 400\nort kaputt\nwarte 400\nort kaputt\nwarte 300\nspielt 0\nrunter 43\nsicht 60'; soll log.txt "Teil coordinates abgeschaltet"; zeig
neu; M="$D/Users/Shared/games/com.mojang/resource_packs/x"; L="$D/Users/1/games/com.mojang/minecraftpe"; mkdir -p "$M" "$L"; touch "$L/options.txt"
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"fremd","version":[2,3,4]}]' > "$L/global_resource_packs.json"
B=1920; head -c 8294400 /dev/zero > testdaten/gross.rgba; printf 'warte 4500\ntaste A1\nwarte 400\nlinks 500 415\nwarte 400\nlinks 1200 500\nwarte 300\n' > testdaten/skript.txt
./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > /dev/null 2>&1; J="Users/1/games/com.mojang/minecraftpe/global_resource_packs.json"; echo "== Java UI"; soll $J b0dd71c1; soll $J fremd; rm -rf "${D:?}/Users"
# Knopf „Basalt Client“ aus dem Pack
python ../test/knopf.py
knopf() {  # Name, soll (auf/zu), Befehle
  neu > /dev/null; printf "warte 4500\n$3\nwarte 700\nbild testdaten/knopf.ppm\n" > testdaten/skript.txt
  ./spiel/probebild.exe testdaten/knopf.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null
  local ist; ist=$(python ../test/knopf.py pruefe); if [ "$ist" = "$2" ]; then echo "   ok: $1: $ist"; else echo "   FEHLER $1: $ist statt $2"; F=1; fi; }
# Farbthema und Profil speichern, im zweiten Lauf laden und neu starten. Der Helfer trägt die Minecraft-Einstellungen erst nach dem Ende ein
echo "== Profile, Farbthema, Neustart"; neu > /dev/null; L="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$L" "$M"
cp -r ../../pack/build/basalt_client/. "$M/"; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]},{"pack_id":"fremd","version":[2,3,4]}]' > "$L/global_resource_packs.json"
opt() { printf "mp_username:Ich\r\ngfx_gamma:$1\r\nkeyboard_type_0_key.chat:$2\r\nlast_xuid:5\r\naudio_main:0.5\r\n" > "$L/options.txt"; }
bild() { ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:" testdaten/aus.txt; grep -q FEHLER testdaten/aus.txt && F=1; }
opt 1 84; printf 'warte 4500\ntaste A1\nwarte 400\nlinks 504 440\nwarte 300\nlinks 800 380\nwarte 300\nlinks 900 461\nwarte 300\nlinks 504 616\nwarte 300\nlinks 800 370\nwarte 300\ntaste 0D\nwarte 300\nlinks 800 370\nwarte 300\ntaste 0D\nwarte 900\n' > testdaten/skript.txt; bild
grep -q midnight "$D"/Users/Shared/games/com.mojang/development_resource_packs/*/farben/aktiv.txt && echo "   ok: Farben im Pack" || { echo "   FEHLER: Farben nicht im Pack"; F=1; }; soll $J fremd; soll einstellungen.json '"thema": "midnight"'; soll profile.json '"gfx_gamma": "1"'; grep -qE "xuid|username" "$D/profile.json" && { echo "   FEHLER: Konto im Profil"; F=1; }
rm "$D/einstellungen.json"; opt 0.3 66; printf 'warte 4500\ntaste A1\nwarte 400\nlinks 504 616\nwarte 300\nlinks 1130 453\nwarte 400\nbild testdaten/profil.ppm\nlinks 732 845\nwarte 200\nschliesst 0\nlinks 732 845\nwarte 1800\nschliesst 1\n' > testdaten/skript.txt; bild
soll einstellungen.json '"thema": "midnight"'; soll Users/1/games/com.mojang/minecraftpe/options.txt "gfx_gamma:0.3"; sleep 4
soll Users/1/games/com.mojang/minecraftpe/options.txt "gfx_gamma:1"; soll Users/1/games/com.mojang/minecraftpe/options.txt "chat:84"; soll Users/1/games/com.mojang/minecraftpe/options.txt "last_xuid:5"; soll options.sicherung.txt "gfx_gamma:0.3"
soll log.txt "2 Minecraft-Einstellungen eingetragen"; soll log.txt "würde jetzt öffnen minecraft:"; [ -f "$D/neustart.json" ] && { echo "   FEHLER: Auftrag liegt noch da"; F=1; }; rm -rf "${D:?}/Users"
# Fadenkreuz: Original weicht nur, solange unseres zu sehen ist. Im Editor malen (4 Punkte oben links) und die Mitte löschen
echo "== Fadenkreuz, Uhr"; neu > /dev/null; echo '{"teile":{"clock":{"an":true},"crosshair":{"an":true}}}' > "$D/einstellungen.json"
printf 'warte 4500\nkreuz an\nkreuzsoll original\nspielt 1\nwarte 100\nkreuzsoll unser\nspielt 0\nwarte 100\nkreuzsoll original\ntaste A1\nwarte 400\nrad -5\nwarte 200\nrechts 1200 700\nwarte 300\nzieh 602 609 662 609\nlinks 742 749\nwarte 900\n' > testdaten/skript.txt
bild; soll einstellungen.json '"form": "000f0000'; soll einstellungen.json '0f78'; soll log.txt "Teil clock: an"
neu '"crosshair":"betrieb"' > /dev/null; sed -i 's/"teile":{}/"teile":{"crosshair":{"an":true}}/' "$D/einstellungen.json"
lauf 4500 'kreuz an\nspielt 1\nwarte 300\nkreuzsoll original\nspielt 0'; soll log.txt "Teil crosshair abgeschaltet"
# X oben rechts schließt das Menü: danach kommen Klicks wieder im Spiel an
echo "== Schließen-Knopf"; neu > /dev/null
printf 'warte 4500\ntaste A1\nwarte 500\nspielbekam 1\nlinks 1000 780\nspielbekam 0\nlinks 1428 257\nwarte 400\nspielbekam 0\nlinks 1000 780\nspielbekam 1\n' > testdaten/skript.txt
./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:" testdaten/aus.txt; grep -q FEHLER testdaten/aus.txt && F=1; [ "$(grep -c "ok: Spiel" testdaten/aus.txt)" = 4 ] || F=1
echo "== Knopf Basalt Client"
knopf "Klick auf Schrift" auf 'links 960 696'; knopf "Klick am Rand" auf 'links 674 646'; knopf "anderer Knopf" zu 'links 960 556'; knopf "daneben" zu 'links 400 696'; knopf "Unterkante darüber" zu 'links 960 610'
knopf "beim Spielen" zu 'spielt 1\nlinks 960 696\nwarte 300\nspielt 0'
knopf "Menü zu, dann Klick" auf 'taste A1\nwarte 500\ntaste 1B\nwarte 600\nlinks 960 696'; knopf "auf und wieder zu" zu 'links 960 696\nwarte 600\ntaste 1B'
# Play-Bildschirm: nachgebaute Seite, weil im Testordner kein Spiel liegt
H=spiel/data/gui/dist/hbui; mkdir -p $H; echo 'neutral20 core:router:changed' > $H/index-test.js
printf '<html><head><script defer src="/hbui/index-test.js"></script></head><body><div id="root"></div></body></html>' > $H/index.html
neu; lauf 4000 'seite unser'; soll log.txt "Teil playscreen: an"
rm -rf "${D:?}"/*; echo '{"teile":{"playscreen":{"an":false}}}' > "$D/einstellungen.json"; echo "== Play Screen aus"; lauf 4000 'seite original'
neu '"playscreen":"fehler"'; lauf 4000 'seite original'; zeig
echo 'neue Fassung' > $H/index-test.js; neu; lauf 4000 'seite original'; soll status.json "Minecraft changed the Play screen"
python ../test/knopf.py dunkel; knopf "Knopf im Escape-Menü" auf 'links 960 696'
neu '"cps":"absturz"'; lauf 4000; echo '{"teile":{}}' > "$D/einstellungen.json"
lauf 4000; soll log.txt "beim Laden von: cps"; soll status.json "locked after a crash while loading"; zeig
# Anzeigen nur beim Spielen, nicht in Minecrafts Menüs (Zeiger frei)
neu; lauf 4500 'bild testdaten/a.ppm\nspielt 1\nwarte 200\nbild testdaten/b.ppm\nspielt 0\nwarte 200\nbild testdaten/c.ppm'
python -c "
a,b,c=[open('testdaten/%s.ppm'%n,'rb').read() for n in 'abc']
import sys; ok=a==c and a!=b; print('   ok: Anzeigen nur beim Spielen' if ok else '   FEHLER: Anzeigen im Menue %s %s'%(a==c,a!=b)); sys.exit(not ok)" || F=1
neu '"fps":"betrieb"'; lauf 4500 'spielt 1\nwarte 300'; soll log.txt "Teil fps abgeschaltet"; soll log.txt "Exception 0xC0000005"; zeig
neu '"cps":"fehler","keystrokes":"pruefung"'; lauf 4000; zeig
neu '"menue":"betrieb"'; lauf 4000 'taste A1\nwarte 300\nspielbekam 1\nlinks 300 300\ntaste 41\nspielbekam 2'; soll log.txt "Teil menue abgeschaltet"; zeig
neu '"overlay":"betrieb"'; lauf 4000 'links 300 300\nspielbekam 1'; soll log.txt "Anzeige ausgefallen"; zeig
neu '"overlay":"pruefung"'; lauf 4000 'taste A1\nlinks 300 300\nspielbekam 2'; zeig
neu; mv spiel/javaclient/client.dll spiel/javaclient/weg.dll; lauf 3500; mv spiel/javaclient/weg.dll spiel/javaclient/client.dll
soll log.txt "client.dll fehlt"
neu; lauf 34000; soll log.txt "Client läuft stabil"; soll zustand.json '"stabil"'
[ -n "$NUR" ] || bash ../test/profile.sh || F=1
[ -n "$NUR" ] || bash ../test/update.sh || F=1
[ -n "$NUR" ] || bash ../test/umschalten.sh || F=1
[ -n "$NUR" ] || bash ../test/namen.sh || F=1
[ -n "$NUR" ] || bash ../test/infobox.sh || F=1
[ -n "$NUR" ] || bash ../test/doppel.sh || F=1
[ -n "$NUR" ] || bash ../test/farbrad.sh || F=1
[ -n "$NUR" ] || bash ../test/rahmen.sh || F=1
[ -n "$NUR" ] || bash ../test/raus.sh || F=1
[ -n "$NUR" ] || bash ../test/rechner.sh || F=1
[ -n "$NUR" ] || bash ../test/ort.sh || F=1
[ -n "$NUR" ] || bash ../test/module.sh || F=1
[ -n "$NUR" ] || bash ../test/stufe3.sh || F=1
[ -n "$NUR" ] || bash ../test/freecam.sh || F=1
[ -n "$NUR" ] || bash ../test/hoehe.sh || F=1
[ -n "$NUR" ] || bash ../test/trash.sh || F=1
[ -n "$NUR" ] || bash ../test/packliste.sh || F=1
[ -n "$NUR" ] || bash ../test/koordinaten.sh || F=1
[ -n "$NUR" ] || bash ../test/niedrig.sh || F=1
[ -n "$NUR" ] || bash ../test/klar.sh || F=1
[ -n "$NUR" ] || bash ../test/meldungen.sh || F=1
[ -n "$NUR" ] || bash ../test/neun.sh || F=1
[ $F = 0 ] && echo "ABLAUF BESTANDEN" || { echo "ABLAUF FEHLERHAFT"; cat "$D/log.txt"; }
exit $F
