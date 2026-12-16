#!/bin/bash
# Spiel normal schließen (nur im Hauptmenü aufrufen!), Log zeigen, Packs installieren
powershell -NoProfile -Command "\$p=Get-Process Minecraft.Windows -EA SilentlyContinue; if(\$p){[void]\$p.CloseMainWindow()}"
for i in $(seq 25); do tasklist | grep -qi minecraft.windows || break; sleep 1; done
grep -v "Sound\]" "$(ls -t "$APPDATA/Minecraft Bedrock/logs/"ContentLog* | head -1)" | grep -v '^\s*$' | sort | uniq -c | sort -rn | head -40
powershell -ExecutionPolicy Bypass -File "$(cygpath -w "$(dirname "$0")/installieren.ps1")"
