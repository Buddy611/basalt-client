#!/bin/bash
# Testet "Basalt Client Installer.exe" in nachgebauten Ordnern mit einem eigenen kleinen Server statt GitHub
cd "$(dirname "$0")/.." || exit 1
T="$PWD/client/build/testdaten/inst all"; PORT=48713; rm -rf "$T"
mkdir -p "$T/netz" "$T/spiel" "$T/daten/Users/Shared/games/com.mojang" "$T/daten/Users/1/games/com.mojang/minecraftpe" "$T/daten/Users/2/games/com.mojang/minecraftpe" "$T/laden & co"
cp teilen/build/* "$T/netz/"; cp "teilen/build/Basalt Client Installer.exe" "$T/laden & co/"
python -m http.server $PORT --bind 127.0.0.1 -d "$(cygpath -w "$T/netz")" >/dev/null 2>&1 & SRV=$!
export BC_QUELLE=http://127.0.0.1:$PORT BC_SPIEL="$(cygpath -w "$T/spiel")" BC_DATEN="$(cygpath -w "$T/daten")"
sleep 1.5; kill -0 $SRV || { echo "Server startet nicht"; exit 1; }
V=$(cat teilen/version.txt)  # danach wird ein Update auf 9.9.9 gespielt
F=0; A=""
r() { A=$("$T/laden & co/Basalt Client Installer.exe" "$1" | cat); }
soll() { if grep -q "$1" <<< "$A"; then echo "   ok: $1"; else echo "   FEHLT: $1"; echo "$A"; F=1; fi; }
P1="$T/daten/Users/1/games/com.mojang/minecraftpe"; P2="$T/daten/Users/2/games/com.mojang/minecraftpe"; L=global_resource_packs.json
datei() { A=$(cat "$1"); }
weg() { if [ -e "$1" ]; then echo "   NOCH DA: $1"; F=1; else echo "   ok: weg"; fi; }
echo "== nie gestartet";  r --install; soll "Start Minecraft once"
touch "$P1/options.txt" "$P2/options.txt"; echo '[{"pack_id":"fremd","subpack":"x","version":[2,3,4]}]' > "$P1/$L"
echo "== fremde Mod";     touch "$T/spiel/wtsapi32.dll"; r --install; soll "another mod"; rm "$T/spiel/wtsapi32.dll"
mkdir -p "$T/daten/Users/Shared/games/com.mojang/development_resource_packs/bedrock_client"
echo "== installieren";   r --install; weg "$T/daten/Users/Shared/games/com.mojang/development_resource_packs/bedrock_client"; soll "Done\."; datei "$T/spiel/javaclient/version.txt"; soll "$V"; datei "$P1/$L"; soll b0dd71c1; soll fremd; datei "$P2/$L"; soll b0dd71c1
cmp "$T/spiel/wtsapi32.dll" client/build/spiel/wtsapi32.dll && cmp "$T/spiel/javaclient/client.dll" client/build/spiel/javaclient/client.dll && cmp "$T/spiel/javaclient/BasaltRestart.exe" client/build/spiel/javaclient/BasaltRestart.exe && diff -r "$T/daten/Users/Shared/games/com.mojang/development_resource_packs/basalt_client" pack/build/basalt_client && echo "   ok: Dateien gleich" || F=1
echo "== schon aktuell";  r --check; soll "installed=$V latest=$V"
echo "== Update";         echo '[]' > "$P2/$L"; sed -i 's/"version": "[^"]*"/"version": "9.9.9"/' "$T/netz/version.json"; r --install; soll "Done\."; datei "$T/spiel/javaclient/version.txt"; soll "9.9.9"; datei "$P2/$L"; soll '^\[\]$'
echo "== beschädigt";     sed -i 's/"sha256": "......../"sha256": "00000000/' "$T/netz/version.json"; r --install; soll "downloaded file is damaged"
kill $SRV; for i in $(seq 20); do curl -s -o /dev/null -m 1 $BC_QUELLE/version.json || break; sleep .5; done
echo "== offline";        r --install; soll "latest=not reachable"; soll "Download from GitHub"
echo "== entfernen";      r --remove; soll "has been removed"; weg "$T/spiel/wtsapi32.dll"; weg "$T/spiel/javaclient"; weg "$T/daten/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; datei "$P1/$L"; soll fremd
rm -rf "$T"; [ $F = 0 ] && echo "INSTALLER BESTANDEN" || { echo "INSTALLER FEHLER"; exit 1; }
