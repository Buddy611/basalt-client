# Mod verwalten. Aufruf:  powershell -ExecutionPolicy Bypass -File client\werkzeuge\mod.ps1 <Befehl>
#   sichern        Welten kopieren und jede Datei vergleichen
#   installieren   die Mod in den Spielordner legen
#   entfernen      Mod wieder aus dem Spielordner nehmen (Einstellungen bleiben)
#   neu-versuchen  Absturzschutz zurücksetzen, gesperrte Teile wieder erlauben
param([Parameter(Mandatory)][ValidateSet('sichern', 'installieren', 'entfernen', 'neu-versuchen')][string]$Befehl)
$ErrorActionPreference = 'Stop'
$projekt = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$spiel = 'C:\XboxGames\Minecraft for Windows\Content'
$daten = Join-Path $env:APPDATA 'Minecraft Bedrock'
$gebaut = Join-Path $projekt 'client\build\spiel'

if (Get-Process 'Minecraft.Windows' -ErrorAction SilentlyContinue) { throw 'Minecraft läuft noch. Bitte erst ganz beenden.' }

function Save-Welten {
    $ziel = Join-Path $projekt ('sicherung\welten-' + (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'))
    $anzahl = 0
    foreach ($nutzer in Get-ChildItem -LiteralPath (Join-Path $daten 'Users') -Directory) {
        $welten = Join-Path $nutzer.FullName 'games\com.mojang\minecraftWorlds'
        if (-not (Test-Path -LiteralPath $welten)) { continue }
        $dateien = @(Get-ChildItem -LiteralPath $welten -Recurse -File -Force)
        if ($dateien.Count -eq 0) { continue }
        $kopie = Join-Path $ziel $nutzer.Name
        robocopy $welten $kopie /E /COPY:DAT /R:1 /W:1 /NFL /NDL /NJH /NJS /NP | Out-Null
        if ($LASTEXITCODE -ge 8) { throw "Kopieren fehlgeschlagen: $welten" }
        foreach ($d in $dateien) {
            $k = Join-Path $kopie $d.FullName.Substring($welten.Length + 1)
            if ((Get-FileHash -LiteralPath $d.FullName).Hash -ne (Get-FileHash -LiteralPath $k).Hash) { throw "Sicherung weicht ab: $k" }
            $anzahl++
        }
    }
    if ($anzahl -eq 0) { throw 'Keine Welten gefunden, Sicherung abgebrochen.' }
    Write-Host "Welten gesichert und geprüft: $anzahl Dateien in $ziel"
}

$lader = Join-Path $spiel 'wtsapi32.dll'
$modOrdner = Join-Path $spiel 'javaclient'
switch ($Befehl) {
    'sichern' { Save-Welten }
    'installieren' {
        if (-not (Test-Path -LiteralPath (Join-Path $spiel 'Minecraft.Windows.exe'))) { throw "Minecraft nicht gefunden: $spiel" }
        foreach ($f in 'wtsapi32.dll', 'javaclient\client.dll', 'javaclient\BasaltRestart.exe') { if (-not (Test-Path (Join-Path $gebaut $f))) { throw "Nicht gebaut: $f" } }
        # Eine wtsapi32.dll, die nicht von uns stammt, nie überschreiben
        if ((Test-Path -LiteralPath $lader) -and -not (Test-Path -LiteralPath $modOrdner)) { throw "Fremde wtsapi32.dll im Spielordner, Abbruch." }
        New-Item -ItemType Directory -Force $modOrdner | Out-Null
        Copy-Item (Join-Path $gebaut 'javaclient\client.dll') $modOrdner -Force
        Copy-Item (Join-Path $gebaut 'javaclient\BasaltRestart.exe') $modOrdner -Force
        Copy-Item (Join-Path $gebaut 'wtsapi32.dll') $lader -Force
        Write-Host "Mod installiert in $spiel"
    }
    'entfernen' {
        if (-not (Test-Path -LiteralPath $modOrdner)) { Write-Host 'Die Mod ist nicht installiert.'; break }
        if (Test-Path -LiteralPath $lader) { Remove-Item -LiteralPath $lader -Force }
        Remove-Item -LiteralPath $modOrdner -Recurse -Force
        Write-Host 'Mod entfernt. Minecraft startet wieder ganz normal.'
    }
    'neu-versuchen' {
        $z = Join-Path $daten 'javaclient\zustand.json'
        if (Test-Path -LiteralPath $z) { Remove-Item -LiteralPath $z -Force }
        Write-Host 'Absturzschutz zurückgesetzt.'
    }
}
