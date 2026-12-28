#!/bin/bash
# Toggle Keys (rennen, schleichen, angreifen, benutzen): was das "Spiel" von der Taste sieht, über Fenster-Meldungen und GameInput
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/umschalten-$(date +%H%M%S)"; L="$D/Users/1/games/com.mojang/minecraftpe"; mkdir -p "$L"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
opt() { printf "ctrl_fullkeyboardgameplay:$1\r\nctrl_togglecrouch_mouse:$2\r\nkeyboard_type_0_key.sneak:16\r\nkeyboard_type_0_key.sprint:17\r\nkeyboard_type_1_key.sneak:88\r\nkeyboard_type_1_key.sprint:$3\r\n" > "$L/options.txt"; }
lauf() { echo "== $1"; printf "warte 4500\n$2\n" > testdaten/skript.txt; ./spiel/probebild.exe "${BILD:-testdaten/gross.rgba}" 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null || { echo "   FEHLER: Ende $?"; F=1; }
  grep -E "ok:|FEHLER" testdaten/aus.txt; grep -q FEHLER testdaten/aus.txt && F=1; }
tk() { echo "{\"teile\":{\"togglekeys\":{\"an\":true,$1},\"fps\":{\"an\":false},\"cps\":{\"an\":false},\"keystrokes\":{\"an\":false}}}" > "$D/einstellungen.json"; }
# alte Einstellungen bis 1.0.13: zwei Module, werden übernommen
an() { echo "{\"teile\":{\"sprint\":{\"an\":$1,\"zeigen\":true},\"sneak\":{\"an\":$2},\"fps\":{\"an\":false},\"cps\":{\"an\":false},\"keystrokes\":{\"an\":false}}}" > "$D/einstellungen.json"; }
opt 0 0 82; an true true
lauf "antippen, nochmal antippen" 'spielt 1\nuntensoll 11 0\ntaste A2\nuntensoll 11 1\nbild testdaten/h1.ppm\ntaste A2\nuntensoll 11 0\ntaste A0\nuntensoll 10 1\nuntensoll 11 0\ntaste A2\nuntensoll 10 1\nuntensoll 11 1\nbild testdaten/h2.ppm'
lauf "echte Taste bleibt gedrückt" 'spielt 1\nrunter A2\ngi 0 0 0 0 162\nuntensoll 11 1\nhoch A2\nuntensoll 11 1\nrunter A2\nuntensoll 11 0\ngi 0 0 0 0 0\nhoch A2\nuntensoll 11 0'
lauf "Chat und Inventar lassen los, danach weiter" 'spielt 1\ntaste A0\nuntensoll 10 1\nspielt 0\nuntensoll 10 0\nrunter A0\nhoch A0\nuntensoll 10 0\nspielt 1\nuntensoll 10 1'
lauf "unser Menü lässt los, Menütaste schaltet nicht um" 'spielt 1\ntaste A2\ntaste A1\nwarte 500\nuntensoll 11 0\nuntensoll 10 0\ntaste 1B\nwarte 600\nuntensoll 11 1\nuntensoll 10 0'
lauf "Notaus" 'spielt 1\ntaste A0\nuntensoll 10 1\nrunter A3\nrunter A1\ntaste 7B\nhoch A1\nhoch A3\nuntensoll 10 0\nuntensoll 11 0'
an false true; lauf "Menütaste duckt nicht" 'spielt 1\nrunter A1\nuntensoll 10 0\ngi 0 0 0 0 161\nuntensoll 10 0\ngi 0 0 0 0 0\nwarte 700\nhoch A1\nspielbekam 0\ntaste A0\nuntensoll 10 1\nrunter A1\nwarte 700\nhoch A1\nuntensoll 10 1\nspielt 0\nuntensoll 10 0'
an false false; lauf "ausgeschaltet: normale Taste" 'spielt 1\nrunter A0\nwarte 50\nhoch A0\nspielbekam 1'
opt 1 0 82; an true true; lauf "andere Belegung (R, X)" 'spielt 1\ntaste 52\nuntensoll 52 1\ntaste 58\nuntensoll 58 1\ntaste A2\nuntensoll 11 0'
opt 0 1 82; lauf "Schleichen schon in Minecraft umgeschaltet" 'spielt 1\ntaste A0\nuntensoll 10 0\nspielt 0\ntaste A1\nwarte 400\nmaus 900 700\nrad -9\nwarte 300\nbild testdaten/h3.ppm\nrechts 800 740\nwarte 300\nbild testdaten/h4.ppm'
opt 0 0 82; tk '"angreifen":true,"benutzen":true'
lauf "Klicks umschalten" 'spielt 1\nuntensoll 01 0\nlinks 900 700\nuntensoll 01 1\nuntensoll 02 0\nlinks 900 700\nuntensoll 01 0\nrechts 900 700\nuntensoll 02 1\nbild testdaten/h5.ppm\nrechts 900 700\nuntensoll 02 0'
lauf "echter Klick gehalten zählt nicht doppelt" 'spielt 1\nlinks 900 700\ngi 0 0 0 1 0\nuntensoll 01 1\nlinks 900 700\nuntensoll 01 0\ngi 0 0 0 0 0\nuntensoll 01 0'
lauf "Klicks enden mit jedem Menü" 'spielt 1\nrechts 900 700\nuntensoll 02 1\nspielt 0\nuntensoll 02 0\nspielt 1\nuntensoll 02 0\nlinks 900 700\nuntensoll 01 1\ntaste A1\nwarte 500\nuntensoll 01 0\ntaste 1B\nwarte 600\nuntensoll 01 0'
tk '"rennen":false,"schleichen":false'; lauf "Klicks und Tasten einzeln aus" 'spielt 1\ntaste A2\nuntensoll 11 0\nlinks 900 700\nuntensoll 01 0'
[ $F = 0 ] && echo "UMSCHALTEN BESTANDEN" || { echo "UMSCHALTEN FEHLERHAFT"; tail -30 "$D/log.txt"; }
exit $F
