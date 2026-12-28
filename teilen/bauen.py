"""Baut die Dateien für ein GitHub-Release in teilen/build (vorher Client bauen: client/werkzeuge/bauen.bat).
Weitergegeben wird nur "Basalt Client Installer.exe", der Rest wird davon geladen. Version steht in teilen/version.txt."""
import hashlib, json, os, re, shutil, subprocess, sys, zipfile
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
subprocess.run([sys.executable, "pack/tools/bauen.py"], check=True)
Z = "teilen/build"; shutil.rmtree(Z, ignore_errors=True); os.makedirs(Z)
version = open("teilen/version.txt").read().strip()
assert f"badge/Version-{version}-" in open("teilen/README.md", encoding="utf-8").read(), "Version im Schild von teilen/README.md anpassen"
minecraft = open("teilen/minecraft.txt").read().strip()
dateien = {"wtsapi32.dll": "client/build/spiel/wtsapi32.dll", "client.dll": "client/build/spiel/javaclient/client.dll", "BasaltRestart.exe": "client/build/spiel/javaclient/BasaltRestart.exe", "Monocraft-LICENSE.txt": "client/schriften/Monocraft-LICENSE.txt"}
P = "pack/build/basalt_client"
for o, _, fs in os.walk(P):
    for f in fs: dateien["pack/" + os.path.relpath(os.path.join(o, f), P).replace("\\", "/")] = os.path.join(o, f)
name = os.environ.get("USERNAME", "")
with zipfile.ZipFile(Z + "/BasaltClient.zip", "w", zipfile.ZIP_STORED) as z:  # ungepackt: so liest der Installer es selbst
    for n, q in sorted(dateien.items()):
        b = open(q, "rb").read()
        assert not name or (name.encode() not in b and name.encode("utf-16-le") not in b), f"Benutzername steht in {q}"
        z.write(q, n)
EXE = "Basalt Client Installer.exe"
fassung = int(re.search(r"BC_FASSUNG (\d+)", open("client/src/installer/fassung.h", encoding="utf-8").read())[1])
exe = open("client/build/installer/" + EXE, "rb").read()
assert not name or (name.encode() not in exe and name.encode("utf-16-le") not in exe), "Benutzername steht im Installer"
open(Z + "/" + EXE, "wb").write(exe)
lies = lambda p, von: re.findall(r'\{"(\w+)", "([^"]+)"', open(p, encoding="utf-8").read().split(von)[1].split("\n};")[0])
assert lies("client/src/client/menue.cpp", "Modul g_module[]{") == lies("client/src/installer/module.h", "kModule[]{"), "client/src/installer/module.h passt nicht zu den Modulen in menue.cpp"
neues = json.load(open("teilen/changelog.json", encoding="utf-8"))
assert neues[0]["version"] == version, "teilen/changelog.json: oben fehlt die neue Version"
json.dump({"version": version, "minecraft": minecraft, "installer": fassung, "sha256": hashlib.sha256(open(Z + "/BasaltClient.zip", "rb").read()).hexdigest(), "launcher": hashlib.sha256(exe).hexdigest(), "changelog": neues}, open(Z + "/version.json", "w"), indent=2)
print(f"Release {version} für Minecraft {minecraft}:", ", ".join(f"{f} ({os.path.getsize(Z + '/' + f) // 1024} KB)" for f in os.listdir(Z)))
