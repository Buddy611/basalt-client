#!/bin/bash
# Quick Leave: zweimal drücken öffnet das Escape-Menü und klickt den Knopf aus dem Pack, einmal drücken macht nichts
cd "$(dirname "$0")/../build" || exit 1
D="$PWD/testdaten/raus"; export JAVACLIENT_TESTORDNER="$(cygpath -w "$D")"; F=0
bild() { python -c "
b=bytearray(b'\x5a\x8c\x3c\xff'*1920*1080)
if $1:
    for y in range(1040,1080): b[y*7680:y*7680+160]=b'\xaa\x3c\x38\xff'*40
open('testdaten/raus.rgba','wb').write(b)"; }
neu() { rm -rf "${D:?}"/*; mkdir -p "$D/Users/1/games/com.mojang/minecraftpe" "$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"
  touch "$D/Users/1/games/com.mojang/minecraftpe/options.txt"; cp ../../pack/build/basalt_client/manifest.json "$D/Users/Shared/games/com.mojang/development_resource_packs/basalt_client/"
  echo "[${3-{\"pack_id\":\"b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10\",\"version\":[1,0,0]\}}]" > "$D/Users/1/games/com.mojang/minecraftpe/global_resource_packs.json"
  echo "{\"teile\":{\"quickleave\":{\"an\":$1}}${2:-}}" > "$D/einstellungen.json"; }
lauf() { printf "$1\n" > testdaten/skript.txt; ./spiel/probebild.exe testdaten/raus.rgba 1920 1080 testdaten/skript.txt > testdaten/aus.txt 2>/dev/null; grep -E "FEHLER|ok:|unbekannt" testdaten/aus.txt; grep -qE "FEHLER|unbekannt" testdaten/aus.txt && F=1; }
soll() { if grep -q "$1" "$D/log.txt"; then echo "   ok: $1"; else echo "   FEHLT: $1"; F=1; fi; }
nicht() { if grep -q "$1" "$D/log.txt"; then echo "   FEHLER: $1"; F=1; else echo "   ok: kein $1"; fi; }
A="warte 4500\nspielt 1\nwarte 300\nspielbekam 0"; ZWEI="taste 23\nwarte 100\ntaste 23\nwarte 60\nspielt 0"
bild True
echo "== Zweimal: 2 Tasten, Esc und ein Klick"; neu true; lauf "$A\n$ZWEI\nwarte 1500\nspielbekam 4"; soll "Schnell verlassen: verlassen"
echo "== Einmal, zu langsam, Modul aus: nichts"; neu true; lauf "$A\ntaste 23\nwarte 800\nspielbekam 1\ntaste 23\nwarte 800\nspielbekam 1"; nicht "Schnell verlassen"
neu false; lauf "$A\n$ZWEI\nwarte 1500\nspielbekam 2"; nicht "Schnell verlassen"
echo "== Knopf nicht da: kein Klick, hört auf"; bild False; neu true; lauf "$A\n$ZWEI\nwarte 5000\nspielbekam 3"; soll "Knopf nicht gefunden"
echo "== Ohne Basalt UI: nichts, nur ein Hinweis"; neu true "" ""; lauf "$A\n$ZWEI\nwarte 1500\nspielbekam 2"; nicht "Schnell verlassen"
echo "== Defekt: nur dieses Teil aus"; neu true ',"entwickler":{"kaputt":{"quickleave":"betrieb"}}'; lauf "$A\n$ZWEI\nwarte 1500\nspielbekam 2"; soll "Teil quickleave abgeschaltet"
[ $F = 0 ] && echo "RAUS BESTANDEN" || { echo "RAUS FEHLERHAFT"; exit 1; }
