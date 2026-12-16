# Building Basalt Client

You only need this if you want to change the code. To play, use the [installer](https://github.com/Buddy611/basalt-client/releases/latest).

## You need

- Windows 10 or 11, 64 bit
- [Visual Studio Build Tools 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022) with "Desktop development with C++"
- Python 3 with Pillow (`pip install pillow`)

## Build

Run from the project folder:

```
client\werkzeuge\bauen.bat
python pack\tools\bauen.py
```

| Result | What it is |
|---|---|
| `client\build\spiel\wtsapi32.dll` | Loader, goes next to `Minecraft.Windows.exe` |
| `client\build\spiel\javaclient\` | The mod itself |
| `pack\build\BasaltUI.mcpack` | The resource pack |
| `client\build\installer\` | The installer |

## Install your own build

Close Minecraft first:

```
powershell -ExecutionPolicy Bypass -File client\werkzeuge\mod.ps1 installieren
powershell -ExecutionPolicy Bypass -File pack\tools\installieren.ps1
```

`mod.ps1 entfernen` removes the mod again. Hold Shift while Minecraft starts to play without it.

## Test without Minecraft

`bash client/test/ablauf.sh` (with Git Bash, takes about 8 minutes) runs the mod in a small test program.
After a Minecraft update, `client\build\spielpruefung.exe` shows which parts of the game are still found.

## Where things are

| Folder | Content |
|---|---|
| `client/src/client` | The mod: menu, modules, drawing. `signaturen.h` holds every search pattern for the game |
| `client/src/lader` | The loader with the crash guard |
| `client/src/installer` | The installer |
| `pack` | The resource pack. All textures are drawn by `pack/tools/texturen_bauen.py` |
| `teilen` | Page, pictures and release script |

Names and comments in the code are German, texts in the game are English.
The mod does not contain any files from Minecraft.
