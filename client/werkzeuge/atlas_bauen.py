"""Packt Schriften und Symbole in ein Bild (RGBA) -> src/client/erzeugt/atlas.bin + atlas.h
Symbole kommen aus design/vorlage.html, damit Vorschau und Mod gleich aussehen."""
import os, re
from fontTools.pens.recordingPen import RecordingPen
from fontTools.svgLib.path import parse_path
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
G = 512
atlas = Image.new("RGBA", (G, G), (255, 255, 255, 0))
x = y = reihe = 0


def lege(bild):
    global x, y, reihe
    w, h = bild.size
    if x + w + 1 > G: x, y, reihe = 0, y + reihe + 1, 0
    assert y + h < G, "Atlas voll"
    atlas.paste(bild, (x, y)); ort = (x, y, w, h); x += w + 1; reihe = max(reihe, h)
    return ort


def weiss(maske):
    b = Image.new("RGBA", maske.size, (255, 255, 255, 0)); b.putalpha(maske.convert("L")); return b


lege(Image.new("RGBA", (4, 4), (255, 255, 255, 255)))  # volle Fläche


def schrift(pfad, groesse, zeichen, k):  # k = so oft feiner rastern: Titel braucht 8 (sonst rundet Pillow Reihen falsch), Monocraft 1 (hat halbe Pixel)
    f, karte, aus = ImageFont.truetype(pfad, groesse * k), TTFont(pfad).getBestCmap(), []
    hoch = groesse + 5
    for c in sorted(zeichen):
        if ord(c) not in karte: print("fehlt in", pfad, repr(c)); continue
        w = int(round(f.getlength(c) / k))
        m = Image.new("L" if k > 1 else "1", ((w + 2) * k, hoch * k)); ImageDraw.Draw(m).text((0, groesse * k), c, 255, font=f, anchor="ls")
        if k > 1: m = m.resize((w + 2, hoch), Image.BOX).point(lambda v: 255 if v >= 128 else 0)
        kasten = m.getbbox()
        if not kasten: aus.append((ord(c), 0, 0, 0, 0, 0, 0, w)); continue
        aus.append((ord(c), *lege(weiss(m.crop(kasten))), kasten[0], kasten[1] - groesse, w))
    return aus


ascii_ = {chr(i) for i in range(32, 127)}
titel = schrift("design/titel.ttf", 10, (ascii_ - set("\"#$'*;=@[\\]^_`{|}~")) | set("ÄÖÜäöüß"), 8)
text = schrift("schriften/Monocraft.ttf", 9, ascii_ | set("ÄÖÜäöüß„“–…²π×÷←∞"), 1)


class Flach(RecordingPen):
    def linien(self):
        aus, akt = [], []
        for art, p in self.value:
            if art == "moveTo":
                if akt: aus.append(akt)
                akt = [p[0]]
            elif art == "lineTo": akt.append(p[0])
            elif art == "curveTo":
                a, (b, c, d) = akt[-1], p
                for i in range(1, 17):
                    t = i / 16; u = 1 - t
                    akt.append(tuple(u**3 * a[k] + 3 * u * u * t * b[k] + 3 * u * t * t * c[k] + t**3 * d[k] for k in (0, 1)))
            elif art in ("closePath", "endPath"):
                if art == "closePath" and akt: akt.append(akt[0])
                if akt: aus.append(akt)
                akt = []
        return aus + ([akt] if akt else [])


def pfade(svg):
    for art, attribute in re.findall(r"<(path|rect|circle)\s([^>]*?)/?>", svg):
        a = dict(re.findall(r'([\w-]+)="([^"]*)"', attribute)); z = lambda k, s=0: float(a.get(k, s))
        if art == "path": d = a["d"]
        elif art == "circle": d = f"M{z('cx')-z('r')} {z('cy')}a{z('r')} {z('r')} 0 1 1 {2*z('r')} 0a{z('r')} {z('r')} 0 1 1 {-2*z('r')} 0z"
        else:
            r, w, h = z("rx"), z("width"), z("height")
            d = f"M{z('x')+r} {z('y')}h{w-2*r}" + (f"a{r} {r} 0 0 1 {r} {r}" if r else "") + f"v{h-2*r}" + (f"a{r} {r} 0 0 1 {-r} {r}" if r else "") + \
                f"h{-(w-2*r)}" + (f"a{r} {r} 0 0 1 {-r} {-r}" if r else "") + f"v{-(h-2*r)}" + (f"a{r} {r} 0 0 1 {r} {-r}" if r else "") + "z"
        s = Flach(); parse_path(d, s)
        yield s.linien(), a.get("class") == "v", z("stroke-width", 3.4)


def symbol(svg, groesse, dick=1.0):
    S = 8; k = groesse * S / 48
    m = Image.new("L", (groesse * S, groesse * S)); d = ImageDraw.Draw(m)
    for linien, voll, breite in pfade(svg):
        r = breite * dick * k / 2
        for l in linien:
            p = [(a * k, b * k) for a, b in l]
            if voll and len(p) > 2: d.polygon(p, fill=255)
            for q in p: d.ellipse((q[0] - r, q[1] - r, q[0] + r, q[1] + r), fill=255)
            if len(p) > 1: d.line(p, fill=255, width=max(1, round(2 * r)))
    return weiss(m.resize((groesse, groesse), Image.BOX).point(lambda v: 255 if v >= 128 else 0))


quelle = open("design/vorlage.html", encoding="utf-8").read()
I = dict(re.findall(r"(?:^|[,{\n])(\w+):'(<[^']*)'", quelle[quelle.index("const I={"):quelle.index("const svg=")]))
bilder = {n: lege(symbol(I[n], 48)) for n in ("mods", "hud", "client", "profil", "status", "fps", "cps", "keys", "palette", "info", "pos", "zoom", "licht", "schild", "java", "uhr", "kreuz", "rennen", "schleichen", "panzer", "trank", "kiste", "fahne", "karte", "frei", "f3", "liste", "rahmen", "shulker", "flug", "flamme", "abwehr", "tropfen", "lava", "chunk", "kasten", "vsync", "keule", "globus", "besatz", "notiz", "handel", "eimer", "zieher", "herz", "namen", "raus", "rechner", "chat", "spielen", "zahnrad")}
bilder |= {n + "_klein": lege(symbol(I[n], 32)) for n in ("spielen", "zahnrad", "laden", "warnung", "sonne", "fps", "cps", "keys", "palette", "status", "info", "pos", "zoom", "licht", "schild", "java", "profil", "uhr", "kreuz", "rennen", "schleichen", "panzer", "trank", "kiste", "fahne", "karte", "frei", "f3", "liste", "rahmen", "shulker", "flug", "flamme", "abwehr", "tropfen", "lava", "chunk", "kasten", "vsync", "keule", "globus", "besatz", "notiz", "handel", "eimer", "zieher", "herz", "namen", "raus", "rechner", "chat")}
# Anzeige „Armor“: selbst gezeichnete Pixelbilder in Grautönen, das Material färbt sie ein
PIXEL = {
    "helm": """....########....
...#llllllmm#...
..#llmmmmmmmd#..
..#lmmmmmmmmd#..
..#lmmmmmmmdd#..
..#lmm####mdd#..
..#lm#....#dd#..
..#mm#....#dd#..
..#dd#....#dd#..
..####....####..""",
    "brust": """..###......###..
.#lll#....#mmm#.
.#lmm##..##mmd#.
.#lmmml##mmmmd#.
.#mm#mmmmmm#dd#.
.#dd#lmmmmd#dd#.
..##.#mmmmd#.##.
....#lmmmmd#....
....#lmmmmd#....
....#mmmmdd#....
....#mmmddd#....
....########....""",
    "beine": """...##########...
...#llmmmmmd#...
...#lmmmmmdd#...
...#lmm##mdd#...
...#lmd##mdd#...
...#lmd##mdd#...
...#lmd##mdd#...
...#lmd##mdd#...
...#mmd##mdd#...
...#ddd##ddd#...
...##########...""",
    "schuhe": """..####....####..
..#lm#....#lm#..
..#lm#....#lm#..
..#mm#....#mm#..
..#mm##..##mm#..
.#lmmd#..#lmmd#.
.#mddd#..#mddd#.
.######..######.""",
    "schwert": """............###.
...........#ll#.
..........#lmm#.
.........#lmm#..
........#lmm#...
.......#lmm#....
......#lmm#.....
.##..#lmm#......
.#l##lmm#.......
..#llmm#........
...#mm#.........
..#d##d#........
.#d#..##........
.##.............""",
    "hacke": """.....######.....
....#llllmm##...
....####mmmmm#..
.......#dmmmm#..
......#d##mmm#..
.....#d#..#mm#..
....#d#...#mm#..
...#d#....#mm#..
..#d#.....#m#...
.#d#.......#....
.##.............""",
    "axt": """........####....
.......#llm#....
......#lmmm##...
.....#lmmmmd#...
.....#mmm##d#...
......#m##d#....
.......##d#.....
......#d#.......
.....#d#........
....#d#.........
...#d#..........
..#d#...........
..##............""",
    "schaufel": """..........####..
.........#llm#..
........#lmmm#..
........#mmmd#..
.......##mmd#...
......#d###.....
.....#d#........
....#d#.........
...#d#..........
..#d#...........
.#d#............
.##.............""",
    "block": """.......##.......
.....##ll##.....
...##llllll##...
..#llllllllll#..
..#mmlllllldd#..
..#mmmmlldddd#..
..#mmmmmddddd#..
..#mmmmmddddd#..
..#mmmmmddddd#..
..#mmmmmddddd#..
...##mmmddd##...
.....##md##.....
.......##.......""",
}
for n, t in PIXEL.items():
    t = t.split("\n"); oben = (16 - len(t)) // 2; z = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    for r, s in enumerate(t):
        for c, v in enumerate(s):
            if v != ".": z.putpixel((c, oben + r), ({"#": 62, "d": 140, "m": 200, "l": 255}[v],) * 3 + (255,))
    bilder[n] = lege(z)
bilder |= {"stift": lege(symbol(I["stift"], 16, 1.5)), "haken": lege(symbol(I["haken"], 16, 1.9))}
ZEIGER = ["#..........", "##.........", "#o#........", "#oo#.......", "#ooo#......", "#oooo#.....", "#ooooo#....", "#oooooo#...", "#ooooooo#..", "#oooooooo#.", "#ooooo#####", "#oo#oo#....", "#o#.#oo#...", "##..#oo#...", "#....#oo#..", ".....#oo#..", "......##..."]
z = Image.new("RGBA", (11, 17), (0, 0, 0, 0))
for r, s in enumerate(ZEIGER):
    for c, v in enumerate(s):
        if v != ".": z.putpixel((c, r), (255, 255, 255, 255) if v == "o" else (0, 0, 0, 255))
bilder["zeiger"] = lege(z)
bilder |= {n: lege(symbol(I[n], 48)) for n in ("laden", "warnung")}  # nur im Installer
bilder["logo"] = lege(Image.open("../logo/v1-48.png").convert("RGBA"))  # ebenso

open("src/client/erzeugt/atlas.bin", "wb").write(atlas.tobytes()); atlas.save("build/atlas.png") if os.path.isdir("build") else None
with open("src/client/erzeugt/atlas.h", "w", encoding="utf-8", newline="\n") as f:
    f.write("// erzeugt von werkzeuge/atlas_bauen.py, nicht von Hand ändern\n#pragma once\nnamespace atlas {\n")
    f.write(f"constexpr int kGroesse = {G};\nstruct Bild {{ short x, y, b, h; }};\nstruct Zeichen {{ int code; short x, y, b, h, dx, dy, weite; }};\n")
    for n, b in bilder.items(): f.write(f"constexpr Bild {n}{{{b[0]}, {b[1]}, {b[2]}, {b[3]}}};\n")
    for n, l in (("kTitel", titel), ("kText", text)):
        f.write(f"constexpr Zeichen {n}[] = {{\n" + "".join("    {" + ", ".join(map(str, q)) + "},\n" for q in l) + "};\n")
    f.write("}  // namespace atlas\n")
print("Atlas bis Zeile", y + reihe, "von", G)
