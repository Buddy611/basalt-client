"""Baut Logo 1 überall ein: Programmsymbole, Pack-Bild, README. Aufruf: python logo/einbauen.py"""
import io, os, struct
from PIL import Image

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
bild = lambda n: Image.open(f"logo/v1-{n}.png").convert("RGBA")

# Symbol von Hand packen: so bleibt jede Größe genau die eigens gezeichnete, 64 ist die doppelte 32
teile = []
for n, b in [(16, bild(16)), (32, bild(32)), (48, bild(48)), (64, bild(32).resize((64, 64), Image.NEAREST)), (256, bild(256))]:
    p = io.BytesIO(); b.save(p, "PNG"); teile.append((n, p.getvalue()))
ort = 6 + 16 * len(teile)
with open("client/src/installer/basalt.ico", "wb") as f:
    f.write(struct.pack("<HHH", 0, 1, len(teile)))
    for n, d in teile: f.write(struct.pack("<BBBBHHII", n % 256, n % 256, 0, 0, 1, 32, len(d), ort)); ort += len(d)
    for _, d in teile: f.write(d)

# Pack-Bild: auf einer dunklen Platte, in Minecrafts Liste ist der Grund sonst zufällig
p = Image.new("RGBA", (296, 296), (0x1E, 0x1E, 0x1F, 255)); p.paste((0x31, 0x32, 0x33, 255), (6, 6, 290, 290)); p.alpha_composite(bild(256), (20, 20))
p.resize((256, 256), Image.LANCZOS).save("pack/kern/pack_icon.png")
# Schriftzug für die GitHub-Seite, ohne leeren Rand
os.makedirs("teilen/images", exist_ok=True)
for grund, name in (("dunkler", "logo-dark"), ("heller", "logo-light")):
    b = Image.open(f"logo/v1-schriftzug-{grund}-grund.png").convert("RGBA"); b.crop(b.getchannel("A").getbbox()).save(f"teilen/images/{name}.png", optimize=True)
print("Symbol, Pack-Bild und teilen/images/logo-*.png geschrieben. Für den Installer danach: python client/werkzeuge/atlas_bauen.py")
