# Baut das gemeinsame Pack und legt es in Bedrocks Entwickler-Ordner (wirkt nach Neustart des Spiels).
# Die vier alten Einzel-Packs werden dabei ersetzt. Minecraft muss zu sein.
# Aufruf:  powershell -ExecutionPolicy Bypass -File pack\tools\installieren.ps1
$ErrorActionPreference = 'Stop'
if (Get-Process 'Minecraft.Windows' -ErrorAction SilentlyContinue) { throw 'Minecraft laeuft noch. Bitte erst ganz beenden.' }
$quelle = Split-Path -Parent $PSScriptRoot
$daten = Join-Path $env:APPDATA 'Minecraft Bedrock\Users'
$ziel = Join-Path $daten 'Shared\games\com.mojang\development_resource_packs'
if (-not (Test-Path $ziel)) { throw "Bedrock-Ordner nicht gefunden: $ziel" }
python (Join-Path $PSScriptRoot 'bauen.py')
if ($LASTEXITCODE -ne 0) { throw 'Bauen fehlgeschlagen' }
$z = Join-Path $ziel 'basalt_client'
robocopy (Join-Path $quelle 'build\basalt_client') $z /MIR /NFL /NDL /NJH /NJS /NP | Out-Null
if ($LASTEXITCODE -ge 8) { throw 'Kopieren fehlgeschlagen' }
Write-Host "installiert: $z"

# Umstieg: alte Einzel-Packs aus den Listen der aktiven Packs nehmen und durch das neue ersetzen
$alt = '5a6c60f9-e04b-4121-ac2f-5041500791e2', 'e4ea60d8-0e71-4ffa-ab73-e0921898e33c', '3a7947e7-9c55-44d2-ac26-146cf2cd5a06', '52442756-5c6c-4226-a812-d9477b5468c0'
$neu = 'b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10'
foreach ($n in Get-ChildItem -LiteralPath $daten -Directory) {
    $liste = Join-Path $n.FullName 'games\com.mojang\minecraftpe\global_resource_packs.json'
    if (-not (Test-Path -LiteralPath $liste)) { continue }
    $packs = @((Get-Content -LiteralPath $liste -Raw -Encoding UTF8 | ConvertFrom-Json) | ForEach-Object { $_ })
    if (-not ($packs | Where-Object { $alt -contains $_.pack_id })) { continue }
    Copy-Item -LiteralPath $liste (Join-Path $quelle 'build\global_resource_packs.vorher.json') -Force
    $bleibt = @($packs | Where-Object { $alt -notcontains $_.pack_id -and $_.pack_id -ne $neu })
    $eintraege = @([pscustomobject]@{ pack_id = $neu; version = @(1, 0, 0) }) + $bleibt
    [IO.File]::WriteAllText($liste, (ConvertTo-Json -InputObject $eintraege -Depth 5))
    Write-Host 'Liste der aktiven Packs umgestellt'
}
foreach ($p in 'javaui_kern', 'javaui_hud', 'javaui_container', 'javaui_pause', 'buddy_java_ui', 'bedrock_client') {
    $o = Join-Path $ziel $p
    if (Test-Path -LiteralPath (Join-Path $o 'manifest.json')) { Remove-Item -LiteralPath $o -Recurse -Force; Write-Host "altes Pack entfernt: $p" }
}
