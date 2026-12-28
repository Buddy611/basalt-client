#!/bin/bash
# Testet "Basalt Client Installer.exe" in nachgebauten Ordnern mit einem eigenen kleinen Server statt GitHub
cd "$(dirname "$0")/.." || exit 1
T="$PWD/client/build/testdaten/inst all"; PORT=48713; rm -rf "$T"
mkdir -p "$T/netz" "$T/spiel" "$T/daten/Users/Shared/games/com.mojang" "$T/daten/Users/1/games/com.mojang/minecraftpe" "$T/daten/Users/2/games/com.mojang/minecraftpe" "$T/laden & co"
cp teilen/build/* "$T/netz/"; cp "teilen/build/Basalt Client Installer.exe" "$T/laden & co/"
python -m http.server $PORT --bind 127.0.0.1 -d "$(cygpath -w "$T/netz")" >/dev/null 2>&1 & SRV=$!
export BC_QUELLE=http://127.0.0.1:$PORT BC_SPIEL="$(cygpath -w "$T/spiel")" BC_DATEN="$(cygpath -w "$T/daten")"
export BC_LAUNCHER="$(cygpath -w "$T/launcher")" BC_LINKS="$(cygpath -w "$T/links.txt")"; X="$T/launcher/Basalt Client.exe"
sleep 1.5; kill -0 $SRV || { echo "Server startet nicht"; exit 1; }
V=$(cat teilen/version.txt)  # danach wird ein Update auf 9.9.9 gespielt
F=0; A=""
r() { A=$("$T/laden & co/Basalt Client Installer.exe" "$1" | cat); }
x() { A=$("$X" "$1" | cat); }  # dieselbe Datei als Launcher
da() { if [ -e "$1" ]; then echo "   ok: da"; else echo "   FEHLT: $1"; F=1; fi; }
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
echo "== Launcher";       da "$X"; da "$T/launcher/start/Basalt Client.lnk"; da "$T/launcher/desktop/Basalt Client.lnk"; cmp "$X" "teilen/build/Basalt Client Installer.exe" || F=1
echo "== aus";            x --off; soll "on=no"; weg "$T/spiel/wtsapi32.dll"; datei "$P1/$L"; soll fremd; grep -q b0dd71c1 "$P1/$L" "$P2/$L" && { echo "   FEHLER: Pack noch an"; F=1; }
echo "== aus, zweimal";   x --off; soll "on=no"; x --play; soll "on=no"; datei "$T/links.txt"; soll "MinecraftUWP"
echo "== aus, Repair";    x --install; soll "on=no"; soll "still switched off"; weg "$T/spiel/wtsapi32.dll"; ! grep -q b0dd71c1 "$P1/$L" || F=1
echo "== wieder an";      x --on; soll "on=yes"; cmp "$T/spiel/wtsapi32.dll" client/build/spiel/wtsapi32.dll || F=1; for p in "$P1/$L" "$P2/$L"; do datei "$p"; soll b0dd71c1; done; datei "$P1/$L"; soll fremd; weg "$T/spiel/javaclient/packs-aus.json"
echo "== Basalt UI war nur bei einem Konto an"; cp "$P2/$L" "$T/merk"; echo '[]' > "$P2/$L"; x --off; x --on; datei "$P2/$L"; soll '^\[\]$'; datei "$P1/$L"; soll b0dd71c1; cp "$T/merk" "$P2/$L"
echo "== schon aktuell";  r --check; soll "installed=$V latest=$V"
echo "== Update";         echo '[]' > "$P2/$L"; sed -i 's/"version": "[^"]*"/"version": "9.9.9"/' "$T/netz/version.json"; rm "$T/links.txt"; x --play; datei "$T/spiel/javaclient/version.txt"; soll "9.9.9"; datei "$T/links.txt"; soll "MinecraftUWP"; datei "$P2/$L"; soll '^\[\]$'
echo "== Launcher erneuert sich"; cp "$T/netz/version.json" "$T/merk"; cp "$X" "$T/netz/Basalt.Client.Installer.exe"; printf x >> "$T/netz/Basalt.Client.Installer.exe"; H=$(sha256sum "$T/netz/Basalt.Client.Installer.exe" | cut -c1-64)
sed -i -e 's/"installer": [0-9]*/"installer": 99/' -e "s/\"launcher\": \"[0-9a-f]*\"/\"launcher\": \"$H\"/" "$T/netz/version.json"; x --check; cmp "$X" "$T/netz/Basalt.Client.Installer.exe" && echo "   ok: neue Datei" || F=1
sed -i 's/"launcher": "......../"launcher": "00000000/' "$T/netz/version.json"; cp "teilen/build/Basalt Client Installer.exe" "$X"; x --check; cmp "$X" "teilen/build/Basalt Client Installer.exe" && echo "   ok: falsche Prüfsumme, alter bleibt" || F=1; cp "$T/merk" "$T/netz/version.json"
echo "== ohne Launcher"; mv "$X" "$T/x"; mv "$T/launcher/start" "$T/s"; r --install-mod; soll "launcher=no"; da "$T/spiel/javaclient/ohne-launcher.txt"; weg "$X"; weg "$T/launcher/start"; mv "$T/s" "$T/launcher/start"; mv "$T/x" "$X"
echo "== beschädigt";     sed -i 's/"sha256": "......../"sha256": "00000000/' "$T/netz/version.json"; r --install; soll "downloaded file is damaged"
kill $SRV; for i in $(seq 20); do curl -s -o /dev/null -m 1 $BC_QUELLE/version.json || break; sleep .5; done
echo "== offline";        r --install; soll "latest=not reachable"; soll "Download from GitHub"; rm -f "$T/links.txt"; x --play; datei "$T/links.txt"; soll "MinecraftUWP"
echo "== entfernen";      x --remove; soll "has been removed"; weg "$X"; weg "$T/launcher/start/Basalt Client.lnk"; weg "$T/launcher/desktop/Basalt Client.lnk"; weg "$T/spiel/wtsapi32.dll"; weg "$T/spiel/javaclient"; weg "$T/daten/Users/Shared/games/com.mojang/development_resource_packs/basalt_client"; datei "$P1/$L"; soll fremd
rm -rf "$T"; [ $F = 0 ] && echo "INSTALLER BESTANDEN" || { echo "INSTALLER FEHLER"; exit 1; }
