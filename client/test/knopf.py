"""Für ablauf.sh: malt ein Menü mit normalem Knopf und dem Knopf „Basalt Client“ (echte Pack-Texturen, Schrift darauf)
oder sagt mit "pruefe", ob das Mod-Menü im Bild offen ist (dann ist der Hintergrund dunkler). Läuft in client/build."""
import sys
from PIL import Image, ImageDraw
GRUND = (90, 140, 60)
if sys.argv[1:] == ["pruefe"]:
    print("zu" if Image.open("testdaten/knopf.ppm").getpixel((1800, 900)) == GRUND else "auf"); sys.exit()
b = Image.new("RGBA", (1920, 1080), (*GRUND, 255)); d = ImageDraw.Draw(b)
for y, n in ((500, "button_borderless_light"), (640, "basalt_client_button")):
    t = Image.open(f"../../pack/kern/textures/ui/{n}.png").convert("RGBA"); k = Image.new("RGBA", (146, 28), (0, 0, 0, 255))  # 1 schwarzer Rand, darin Nineslice
    for j in range(26):
        for i in range(144): k.putpixel((i + 1, j + 1), t.getpixel((0 if i == 0 else 7 if i == 143 else 3, 0 if j == 0 else j - 18 if j > 23 else 3)))
    if n == "basalt_client_button" and "dunkel" in sys.argv: k.paste(Image.open("../../pack/pause/textures/ui/basalt_client_button_dunkel.png").convert("RGBA").getpixel((3, 3)), (4, 4, 142, 22))
    b.paste(k.resize((584, 112), Image.NEAREST), (668, y))
    for x in range(800, 1120, 16):
        d.rectangle((x + 4, y + 44, x + 11, y + 72), fill=(62, 62, 62, 255)); d.rectangle((x, y + 40, x + 7, y + 68), fill=(255, 255, 255, 255))
open("testdaten/knopf.rgba", "wb").write(b.tobytes())
