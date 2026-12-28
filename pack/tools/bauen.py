"""Macht aus den Teilen kern, hud, container, pause EIN Pack:
pack/build/basalt_client (Ordner) und pack/build/BasaltUI.mcpack (zum Teilen, Doppelklick installiert es).
Die Teile bleiben getrennt, damit man sie einzeln bearbeiten kann."""
import json, os, re, shutil, zipfile
from PIL import Image
import themen

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
TEILE, ZIEL, VERSION = ("kern", "hud", "container", "pause"), "build/basalt_client", [1, 0, 0]
PACK, MODUL = "b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10", "b0dd71c2-2f64-4d0b-8a97-1c3e5d7f9a20"  # PACK steht auch in client/src/client/packs.cpp
NUMMER = open("../teilen/version.txt", encoding="utf-8").read().strip()  # für @BASALT_VERSION@
assert re.fullmatch(r"\d+\.\d+\.\d+", NUMMER), f"teilen/version.txt: {NUMMER}"
shutil.rmtree("build", ignore_errors=True); os.makedirs(ZIEL)


def werte(pfad):
    return json.loads(re.sub(r"^\s*//.*$", "", open(pfad, encoding="utf-8").read(), flags=re.M))


variablen = {}
for t in TEILE:
    for ordner, _, dateien in os.walk(t):
        for d in dateien:
            q = os.path.join(ordner, d); rel = os.path.relpath(q, t).replace("\\", "/")
            if rel in ("manifest.json", "pack_icon.png"): continue
            if rel == "ui/_global_variables.json":
                neu = werte(q); doppelt = variablen.keys() & neu.keys()
                assert not doppelt, f"doppelte Variable {doppelt}"
                variablen |= neu; continue
            z = f"{ZIEL}/{rel}"
            assert not os.path.exists(z), f"{rel} kommt in zwei Teilen vor"
            os.makedirs(os.path.dirname(z), exist_ok=True); shutil.copyfile(q, z)
            if rel.endswith(".json"):
                text = open(q, encoding="utf-8").read()
                if "@BASALT_VERSION@" in text: open(z, "w", encoding="utf-8", newline="\n").write(text.replace("@BASALT_VERSION@", NUMMER))
# Je Farbthema dieselben Bilder in anderer Farbe. Die Mod kopiert das gewählte Thema nach textures/ui (packs.cpp).
# Keine Unterpacks ("subpacks"): damit meldet Minecraft 1.26.71.1 bei jedem Start eine fehlende Textur „data/images“.
for t in themen.THEMEN:
    ordner = f"{ZIEL}/farben/{t[0]}"; os.makedirs(ordner)
    hell, dunkel = themen.marken(t)
    for d in sorted(os.listdir(f"{ZIEL}/textures/ui")):
        if not d.endswith(".png"): continue
        b = Image.open(f"{ZIEL}/textures/ui/{d}").convert("RGBA"); pixel = b.load()
        for x in range(b.width):
            for y in range(b.height):
                p = pixel[x, y]; pixel[x, y] = (*(hell if p[:3] == themen.MARKE else dunkel if p[:3] == themen.MARKE_DUNKEL else p[:3] if p[:3] in (themen.MARKE_EIMER, themen.MARKE_RAUS) else themen.toenen(p[:3], t)), p[3])
        b.save(f"{ordner}/{d}")
json.dump(variablen, open(f"{ZIEL}/ui/_global_variables.json", "w", encoding="utf-8"), indent=2)
json.dump({"format_version": 2,
           "header": {"name": "Basalt UI", "description": "Gray buttons, menus, chat and containers", "uuid": PACK, "version": VERSION, "min_engine_version": [1, 26, 70]},
           "modules": [{"type": "resources", "uuid": MODUL, "version": VERSION}]}, open(f"{ZIEL}/manifest.json", "w", encoding="utf-8"), indent=2)
shutil.copyfile("kern/pack_icon.png", f"{ZIEL}/pack_icon.png")
n = 0
with zipfile.ZipFile("build/BasaltUI.mcpack", "w", zipfile.ZIP_DEFLATED) as zf:
    for ordner, _, dateien in os.walk(ZIEL):
        for d in sorted(dateien):
            q = os.path.join(ordner, d); zf.write(q, os.path.relpath(q, ZIEL)); n += 1
print(f"Basalt UI {'.'.join(map(str, VERSION))}: {n} Dateien, {os.path.getsize('build/BasaltUI.mcpack') // 1024} KB")
