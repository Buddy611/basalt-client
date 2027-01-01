#!/bin/bash
# Modul „Chat“: mit der Taste ausblenden, Breite und Schrift im Pack, defekt = Minecrafts Chat bleibt
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/chat-$(date +%H%M%S)"; K="$D/Users/1/games/com.mojang/minecraftpe"; M="$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; mkdir -p "$K" "$M"; touch "$K/options.txt"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
[ -s testdaten/gross.rgba ] || head -c 8294400 /dev/zero > testdaten/gross.rgba
pack() { cp -r ../../pack/build/basalt_client/. "$M/"; }
start() { printf "warte 3500\n$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/gross.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>&1 || { echo "   FEHLER: Absturz"; F=1; }; grep -E "ok:|FEHLER|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
soll() { if grep -q -- "$2" "$3"; then echo "   ok: $1"; else echo "   FEHLER: $1"; F=1; fi; }
# Breite und Schrift, wie Minecraft die Datei liest
ist() { python - "$(cygpath -m "$M/ui/hud_screen.json")" "$1" "$2" "$3" <<'P' || F=1
import json,re,sys
d=json.loads(re.sub(r"^\s*//.*$","",open(sys.argv[1],encoding="utf-8").read(),flags=re.M))
c=d["root_panel/chat_stack/chat_panel"]; ist=(c["size"],c["max_size"],d["chat_label"].get("font_scale_factor","-"))
assert not isinstance(ist[2],str) or ist[2]=="-", "keine Rechnung"
b=int(sys.argv[3]); ok=ist[:2]==([b,"fill"],[b,"100%"]) and str(ist[2])==sys.argv[4]; print("   %s: %s %s"%("ok" if ok else "FEHLER",sys.argv[2],ist)); sys.exit(not ok)
P
}
wunsch() { echo "{\"teile\":{\"chat\":{\"an\":$1,\"breite\":$2,\"schrift\":$3}}$4}" > "$D/einstellungen.json"; }
pack; echo '[{"pack_id":"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10","version":[1,0,0]}]' > "$K/global_resource_packs.json"
echo "== Taste"; wunsch true 100 100
start 'spielt 1\nwarte 300\nchatsoll 0\ntaste 48\nwarte 300\nchatsoll 1\nbild testdaten/c1.ppm\nwarte 1500\nchatsoll 1\ntaste 48\nwarte 300\nchatsoll 0\ntaste 48\nwarte 300\nchatsoll 1\nchatsoll 2\nwarte 400\nchatsoll 0'
soll "Fehler schaltet nur den Chat ab" "Teil chat abgeschaltet" "$D/log.txt"; ist "Pack unverändert" 320 -
echo "== aus und Failsafe"; wunsch false 70 80; start 'spielt 1\ntaste 48\nwarte 300\nchatsoll 0'; ist "Modul aus: Pack original" 320 -
wunsch true 100 100 ',"entwickler":{"kaputt":{"chat":"pruefung"}}'; start 'spielt 1\ntaste 48\nwarte 300\nchatsoll 0'
wunsch true 100 100 ',"entwickler":{"kaputt":{"chat":"betrieb"}}'; start 'spielt 1\ntaste 48\nwarte 300\nchatsoll 0'; soll "Fehler im Betrieb: nur der Chat aus" "Teil chat abgeschaltet" "$D/log.txt"
[ "$(tail -n 60 "$D/log.txt" | grep -c "chat abgeschaltet: Exc")" = 1 ] && echo "   ok: nur einmal gemeldet" || { echo "   FEHLER: mehrmals gemeldet"; F=1; }
echo "== Größe"; wunsch true 70 80; start; ist "kleiner" 224 0.8
pack; start; ist "nach neuer Pack-Installation wieder" 224 0.8
printf 'chat_font_size:12\r\nchat_typeface:1\r\n' > "$K/options.txt"; pack; start; ist "glatte Schrift, Größe 12" 224 0.96
printf 'chat_font_size:12\r\nchat_typeface:0\r\n' > "$K/options.txt"; wunsch true 50 50; start; ist "normale Schrift, kleinste Größe" 160 0.5; : > "$K/options.txt"
wunsch true 150 100; start; ist "breiter, Schrift original" 480 -
wunsch true 100 100; start 'taste A1\nwarte 600\nlinks 1296 256\nwarte 200\ntext chat\nwarte 400\nbild testdaten/c3.ppm\nrechts 800 420\nwarte 600\nbild testdaten/c4.ppm'; ist "wieder original" 320 -
[ $F = 0 ] && echo "CHAT BESTANDEN" || { echo "CHAT FEHLERHAFT"; tail -25 "$D/log.txt"; }
exit $F
