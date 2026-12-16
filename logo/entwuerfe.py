"""Logo-Entwürfe für Basalt Client. Aufruf: python logo/entwuerfe.py (braucht Pillow und numpy), schreibt alles neben sich.
Licht kommt immer von oben links. Pixel-Varianten werden je Größe eigens gerechnet und nur ganzzahlig vergrößert."""
import math, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ORT = os.path.dirname(os.path.abspath(__file__))
RAND, DUNKEL, FLAECHE, AKZENT = 0x1E1E1F, 0x313233, 0x48494A, 0xA6A3A0   # wie im Mod-Menü
GLUT = [(0, 0xFFE08A), (.28, 0xFFA53A), (.62, 0xE8571A), (1, 0x7A2110)]


def rgb(v): return (v >> 16 & 255, v >> 8 & 255, v & 255)
def misch(a, b, t): return tuple(round(x + (y - x) * t) for x, y in zip(a, b))
def glut(t):
    t = min(1, max(0, t))
    for (a, ca), (b, cb) in zip(GLUT, GLUT[1:]):
        if t <= b: return misch(rgb(ca), rgb(cb), (t - a) / (b - a))


class Bild:
    """Pixelbild mit durchsichtigem Grund."""
    def __init__(self, n): self.n = n; self.p = np.zeros((n, n, 4), np.uint8)
    def maske(self): return self.p[..., 3] > 0
    def fuell(self, m, farbe): self.p[m] = (*(rgb(farbe) if isinstance(farbe, int) else farbe), 255)
    def rand(self, farbe=RAND):
        m = self.maske(); self.fuell(weiten(m) & ~m, farbe)
    def bild(self): return Image.fromarray(self.p, "RGBA")


def schieb(m, dx, dy):
    r = np.zeros_like(m); h, b = m.shape
    r[max(0, dy):h + min(0, dy), max(0, dx):b + min(0, dx)] = m[max(0, -dy):h + min(0, -dy), max(0, -dx):b + min(0, -dx)]
    return r
def weiten(m): return m | schieb(m, 1, 0) | schieb(m, -1, 0) | schieb(m, 0, 1) | schieb(m, 0, -1)


def sechseck(n, x, y, b, h, stufe=2):
    """Stehendes Sechseck auf ganzen Pixeln, Schräge 2:1."""
    m = np.zeros((n, n), bool)
    for r in range(h):
        halb = min(b // 2, stufe * (min(r, h - 1 - r) + 1))
        m[y + r, x + b // 2 - halb:x + b - b // 2 + halb] = True
    return m


def platte(g, m, flaeche, hell, dunkel, d, links=None, rechts=None):
    """Erhabene Platte: Kanten oben und links hell, unten und rechts dunkel."""
    o = u = l = r = m
    for i in range(1, d + 1): o, u, l, r = o & schieb(m, 0, i), u & schieb(m, 0, -i), l & schieb(m, i, 0), r & schieb(m, -i, 0)
    g.fuell(m, flaeche)
    g.fuell(m & ~l, links or hell); g.fuell(m & ~r, rechts or dunkel)
    g.fuell(m & ~u, dunkel); g.fuell(m & ~o, hell)


# ---------------------------------------------------------------- 1: Säulengruppe, räumlich
def saeule(g, x, y, b, q, unten, kanten, toene, linie=1):
    """Sechseckige Säule schräg von oben: Deckel 2q hoch, Seiten links/vorn/rechts, unten abgeschlossen wie der Deckel."""
    oben, licht, links, vorn, rechts, fuge = toene
    for i in range(b):
        e = q - 1 - i if i < q else i - (b - q) if i >= b - q else -1   # Abstand von der geraden Vorderkante
        a = y + e + 1 if e >= 0 else y
        z = y + 2 * q - 1 - (e + 1 if e >= 0 else 0)                    # letzte Zeile des Deckels
        u = unten - (e + 1 if e >= 0 else 0)
        seite = links if i < q else rechts if i >= b - q else vorn
        for j in range(z + 1, min(u, g.n - 1) + 1): g.p[j, x + i] = (*rgb(seite), 255)
        for j in range(a, z + 1): g.p[j, x + i] = (*rgb(oben), 255)
        if kanten:
            for j in range(a, a + linie): g.p[j, x + i] = (*rgb(licht), 255)
            for j in range(z + 1, z + 1 + linie): g.p[j, x + i] = (*rgb(fuge), 255)


TON = dict(hell=(0xDCD9D6, 0xFFFFFF, 0x9A9794, 0x7B7977, 0x4C4C4D, 0x5E5D5C),
           mittel=(0xBAB7B4, 0xE2DFDC, 0x858280, 0x686766, 0x414142, 0x504F4F),
           dunkel=(0x8F8C8A, 0xBDBAB7, 0x6A6967, 0x535354, 0x363637, 0x414141),
           vorn16=(0xA6A3A0, 0xA6A3A0, 0x565555, 0x48494A, 0x2E2E2F, 0x363636),
           tief=(0x72706F, 0x9C9997, 0x565555, 0x444546, 0x2E2E2F, 0x363636))


def v1(n):
    g = Bild(n)
    if n == 16:
        for x, y, u, t in ((5, 0, 13, "hell"), (0, 3, 13, "mittel"), (10, 6, 13, "mittel"), (5, 9, 15, "vorn16")): saeule(g, x, y, 6, 1, u, False, TON[t])
        return g.bild()
    b, q, x0, xs, ys = {64: (24, 6, 2, 18, (2, 17, 27, 37)), 32: (12, 3, 1, 9, (1, 8, 13, 18)), 48: (18, 4, 1, 14, (1, 12, 20, 28))}[n]
    boden = n - 2
    for x, y, u, t in ((x0 + xs, ys[0], boden - 2 * q, "hell"), (x0, ys[1], boden - q, "mittel"), (x0 + 2 * xs, ys[2], boden - q, "dunkel"), (x0 + xs, ys[3], boden, "tief")):
        saeule(g, x, y, b, q, u, True, TON[t])
    g.rand()
    return g.bild()


# ---------------------------------------------------------------- 2: Glutfuge, drei Säulen von oben
PLATTEN2 = ((0x8E8B89, 0xDCD9D6, 0x5E5C5B), (0x626263, 0x9A9897, 0x3F4041), (0x4B4C4E, 0x858381, 0x313233))
V2_16 = """.AAAAa....BBBBb.
AAAAAAa..BBBBBBb
Aaaaaaa4rBbbbbbb
Aaaaaaa34Bbbbbbb
Aaaaaaa23Bbbbbbb
Aaaaaaa12Bbbbbbb
DaaaaaD11Dbbbbbe
.DDDDD2112eeeee.
...4321111234...
.....2CCCC2.....
....CCCCCCCd....
....Cccccccd....
....Cccccccd....
....Cccccccd....
....Cccccccd....
.....dddddd.....""".split("\n")


def v2(n):
    if n > 64: return v2_glatt(n)
    g = Bild(n)
    if n == 16: return v2_klein()
    b, h, xs, y1, y2, d = {32: (14, 16, (1, 17, 9), 1, 15, 1), 48: (22, 24, (1, 25, 13), 1, 22, 2), 64: (30, 34, (1, 33, 17), 1, 29, 3)}[n]
    ms = [sechseck(n, x, y, b, h) for x, y in zip(xs, (y1, y1, y2))]
    alle = ms[0] | ms[1] | ms[2]
    nah = [weiten(weiten(m)) for m in ms]
    fuge = ((nah[0] & nah[1]) | (nah[0] & nah[2]) | (nah[1] & nah[2])) & ~alle
    yy, xx = np.mgrid[0:n, 0:n]; mx, my = (n - 1) / 2, y2 - 1.5
    fuge |= (np.hypot(xx - mx, yy - my) < 3) & ~alle
    for j, i in zip(*np.nonzero(fuge)):
        w = math.hypot(i - mx, j - my) / (h * .56)
        if w < 1.05: g.p[j, i] = (*glut(w), 255)
    for m, (f, hell, dunkel) in zip(ms, PLATTEN2): platte(g, m, f, hell, dunkel, d)
    g.rand()
    return g.bild()


def v2_klein():
    """16 Pixel von Hand: Ziffern = Glut von hell nach dunkel."""
    (a, A, D), (b, B, e), (c, C, d) = PLATTEN2
    f = dict(zip("aADbBecCd1234r", (a, A, D, b, B, e, c, C, d, 0xFFE08A, 0xFFA53A, 0xE8571A, 0xB03A16, 0x7A2110))); g = Bild(16)
    for y, z in enumerate(V2_16):
        for x, s in enumerate(z):
            if s != ".": g.p[y, x] = (*rgb(f[s]), 255)
    return g.bild()


def v2_glatt(n, f=4):
    s = n * f; im = Image.new("RGBA", (s, s)); d = ImageDraw.Draw(im)
    R = s * .277; c = s / 2; my = s * .5
    mitten = [(c - R * math.sqrt(3) / 2, my - R * .75), (c + R * math.sqrt(3) / 2, my - R * .75), (c, my + R * .75)]
    eck = lambda m, r: [(m[0] + r * math.cos(math.radians(60 * k - 90)), m[1] + r * math.sin(math.radians(60 * k - 90))) for k in range(6)]
    kx, ky = c, my - R * .25
    for p in mitten: d.polygon(eck(p, R), fill=(*rgb(RAND), 255))
    # Glut liegt nur in den drei Fugen zwischen den Platten, innen am hellsten
    yy, xx = np.mgrid[0:s, 0:s]; w = np.hypot(xx - kx, yy - ky) / R
    st = [a for a, _ in GLUT]; co = np.array([rgb(b) for _, b in GLUT])
    feld = np.stack([np.interp(w, st, co[:, k]) for k in range(3)], -1).astype(np.uint8)
    m = Image.new("L", (s, s)); md = ImageDraw.Draw(m)
    for a in (-90, 30, 150): md.line([(kx, ky), (kx + R * .93 * math.cos(math.radians(a)), ky + R * .93 * math.sin(math.radians(a)))], fill=255, width=int(R * .20))
    im.paste(Image.fromarray(feld), (0, 0), m)
    for p, (f0, hell) in zip(mitten, ((0x8E8B89, 1.0), (0x626263, .8), (0x4B4C4E, .75))):
        aussen, innen = eck(p, R * .90), eck(p, R * .72)
        for k in range(6):
            a = math.radians(60 * k - 60); l = math.cos(a - math.radians(-120))   # Licht von oben links
            t = misch(rgb(f0), (255, 255, 255), .62 * l * hell) if l > 0 else misch(rgb(f0), (0, 0, 0), -.45 * l)
            mi = ((aussen[k][0] + aussen[(k + 1) % 6][0]) / 2, (aussen[k][1] + aussen[(k + 1) % 6][1]) / 2)
            if math.hypot(mi[0] - kx, mi[1] - ky) < R * .7: t = misch(t, rgb(0xE8571A), .38)  # Widerschein der Glut
            d.polygon([aussen[k], aussen[(k + 1) % 6], innen[(k + 1) % 6], innen[k]], fill=(*t, 255))
        d.polygon(innen, fill=(*rgb(f0), 255))
    return im.resize((n, n), Image.LANCZOS)


# ---------------------------------------------------------------- 3: Wappen, Säulen vor Glut
BAENDER = (0x5A1B12, 0x8E2A12, 0xC8431A, 0xE8691F, 0xFF9A35, 0xFFC864)

TON3 = ((0xA6A3A0, 0xE8E5E2, 0x6A6967, 0x48494A, 0x2A2A2B, 0x313233), (0x8B8987, 0xC9C6C3, 0x5A5A5A, 0x3C3D3E, 0x232324, 0x2A2A2B))


def v3(n):
    g = Bild(n)
    rahmen, d, b, q, hoehen = {   # Säulen im Abstand 3/4 b, gerade hinten, ungerade vorn
        16: ((1, 0, 14, 16), 1, 4, 0, (8, 5, 8, 11)),
        32: ((3, 1, 26, 30), 2, 8, 2, (18, 13, 7, 17, 21)),
        48: ((4, 1, 40, 46), 3, 12, 3, (27, 19, 10, 26, 32)),
        64: ((5, 1, 54, 62), 4, 16, 4, (36, 25, 13, 34, 42))}[n]
    x0, y0, B, H = rahmen
    aussen = sechseck(n, *rahmen); innen = sechseck(n, x0 + d, y0 + d, B - 2 * d, H - 2 * d)
    oben, unten = y0 + d, max(hoehen) + 2 * q
    for j in range(n):
        i = min(len(BAENDER) - 1, max(0, (j - oben) * len(BAENDER) // (unten - oben)))
        z = np.zeros_like(innen); z[j] = True; g.fuell(innen & z, BAENDER[i])
    s = Bild(n)
    if n == 16:
        for k, y in enumerate(hoehen):
            x = 2 + 3 * k
            for e, f in enumerate((0x7B7977, 0x535354, 0x2A2A2B)): s.p[y:, x + e] = (*rgb(f), 255)
            s.p[y, x:x + 3] = (*rgb(0xDCD9D6), 255)
    else:
        st = b * 3 // 4; links = n // 2 - 2 * st - b // 2
        for k in (0, 2, 4, 1, 3): saeule(s, links + k * st, hoehen[k], b, q, n + q, True, TON3[k % 2], 1)
    m = s.maske() & innen; g.p[m] = s.p[m]
    platte(g, aussen & ~innen, 0x8B8987, 0xDCD9D6 if n > 16 else AKZENT, 0x565555, 1 if n < 48 else 2, 0xBDBAB7, 0x686766)
    if n > 16:
        g.fuell(innen & ~(schieb(innen, 0, 1) & schieb(innen, 0, -1) & schieb(innen, 1, 0) & schieb(innen, -1, 0)), RAND)
        g.rand()
    return g.bild()


# ---------------------------------------------------------------- 4: Sechskant-C um einen Kern, wie eine Menüplatte
def v4(n):
    g = Bild(n)
    a, i, k, (o, u, ab), d = {  # außen, Loch, Kern als x, y, b, h; Öffnung oben, unten, ab Spalte; Kantenbreite
        16: ((1, 0, 14, 16), (4, 4, 8, 8), (6, 6, 4, 4), (6, 10, 10), 1),
        32: ((3, 1, 26, 30), (9, 8, 14, 16), (11, 11, 10, 10), (12, 20, 18), 1),
        48: ((4, 1, 40, 46), (14, 12, 20, 24), (18, 17, 12, 14), (18, 30, 26), 2),
        64: ((5, 1, 54, 62), (18, 16, 28, 32), (23, 22, 18, 20), (25, 39, 36), 2)}[n]
    aussen, loch = sechseck(n, *a), sechseck(n, *i)
    ring = aussen & ~loch; ring[o:u, ab:] = False
    g.fuell(aussen, 0x2A2A2B)
    schatten = schieb(ring, d, d) & aussen & ~ring
    g.fuell(schatten, RAND)
    platte(g, ring, 0x8B8987, 0xDCD9D6 if n > 16 else 0xBAB7B4, 0x565555, d, 0xBDBAB7 if n > 16 else AKZENT, 0x686766)
    kern = sechseck(n, *k)
    if n == 16: kern[6, 6] = kern[6, 9] = kern[9, 6] = kern[9, 9] = False
    platte(g, kern, 0xE2DFDC, 0xFFFFFF, 0x8B8987, d, 0xFFFFFF, 0xA6A3A0)
    if n > 16: g.rand()
    return g.bild()


ZEICHEN = (v1, v2, v3, v4)

# ---------------------------------------------------------------- Schriftzug: eigene Buchstaben, Strich 2, Ecken abgeschlagen
ABC = {
    "B": "######. ####### ##...## ##...## ######. ######. ##...## ##...## ####### ######.",
    "A": ".#####. ####### ##...## ##...## ####### ####### ##...## ##...## ##...## ##...##",
    "S": ".###### ####### ##..... ##..... ######. .###### .....## .....## ####### ######.",
    "L": "##..... ##..... ##..... ##..... ##..... ##..... ##..... ##..... ####### .######",
    "T": "######## ######## ...##... ...##... ...##... ...##... ...##... ...##... ...##... ...##...",
    "C": ".###### ####### ##..... ##..... ##..... ##..... ##..... ##..... ####### .######",
    "I": "## ## ## ## ## ## ## ## ## ##",
    "E": "####### ####### ##..... ##..... ######. ######. ##..... ##..... ####### #######",
    "N": "##...## ###..## ###..## ####.## ####.## ##.#### ##.#### ##..### ##..### ##...##"}


def wort(text, farbe, luecke):
    felder = [np.array([[c == "#" for c in z] for z in ABC[b].split()]) for b in text]
    m = np.zeros((10, sum(f.shape[1] for f in felder) + luecke * (len(text) - 1)), bool); x = 0
    for f in felder: m[:, x:x + f.shape[1]] = f; x += f.shape[1] + luecke
    r = np.zeros((*m.shape, 4), np.uint8); r[m] = (*rgb(farbe), 255)
    return Image.fromarray(r, "RGBA")


def mono(text, farbe):
    """Monocraft (OFL-1.1) auf ganzen Pixeln: 9 px Schriftgröße = 1 Pixel je Bildpunkt."""
    f = ImageFont.truetype(os.path.join(ORT, "../client/schriften/Monocraft.ttf"), 9)
    m = Image.new("1", (200, 20)); ImageDraw.Draw(m).text((2, 2), text, 1, f)
    m = m.crop(m.getbbox()); r = Image.new("RGBA", m.size); r.paste((*rgb(farbe), 255), (0, 0), m)
    return r


def gross(b, k): return b.resize((b.width * k, b.height * k), Image.NEAREST)


def gesperrt(text, farbe, breite, f, k):
    """Monocraft-Buchstaben gleichmäßig auf eine Breite (Rasterpunkte) verteilt."""
    bs = [gross(mono(c, farbe), f * k) for c in text]; r = Image.new("RGBA", (breite * k, bs[0].height))
    frei = breite * k - sum(b.width for b in bs); x = 0
    for n, b in enumerate(bs): r.alpha_composite(b, (round((x + frei * n / (len(bs) - 1)) / k) * k, 0)); x += b.width
    return r


def kombi(i, hell, k=8):
    """Zeichen und Schriftzug auf gemeinsamem 64er-Raster, k Bildpunkte je Rasterpunkt. hell = für hellen Grund."""
    a, b = (RAND, 0x686766) if hell else (0xF2F2F2, AKZENT)
    z = ZEICHEN[i](64 * k if i == 1 else 64); z = z if i == 1 else gross(z, k)
    teile = []   # Bild, x, y im Raster
    if i == 1: b = 0xC8431A if hell else 0xE8691F
    if i in (0, 1): teile = [(gross(wort("BASALT", a, 2), 2 * k), 0, 9), (gross(wort("CLIENT", b, 3), 2 * k), 0, 35)]
    elif i == 2: teile = [(gross(wort("BASALT", a, 2), 3 * k), 0, 8), (gesperrt("CLIENT", b, 159, 2, k), 0, 46)]
    else: teile = [(gross(wort("BASALT", a, 2), 2 * k), 0, 22), (gross(wort("CLIENT", b, 2), 2 * k), 120, 22)]
    breit = max(x * k + t.width for t, x, _ in teile)
    r = Image.new("RGBA", (64 * k + 10 * k + breit, 64 * k)); r.alpha_composite(z, (0, 0))
    for t, x, y in teile: r.alpha_composite(t, (74 * k + x * k, y * k))
    return r


def uebersicht():
    schrift = lambda g: ImageFont.truetype(os.path.join(ORT, "../client/schriften/Monocraft.ttf"), g)
    namen = ("Säulen", "Glutfuge", "Wappen", "Sechskant-C")
    KB, KH, KOPF = 840, 430, 90
    b = Image.new("RGB", (2 * KB + 60, 2 * (KOPF + 2 * KH) + 60), (0x48, 0x49, 0x4A)); d = ImageDraw.Draw(b)
    for i in range(4):
        x0, y0 = 20 + i % 2 * (KB + 20), 20 + i // 2 * (KOPF + 2 * KH + 20)
        d.rectangle((x0, y0, x0 + KB - 1, y0 + KOPF - 1), fill=rgb(DUNKEL))
        d.text((x0 + 24, y0 + 14), f"{i + 1}  {namen[i]}", fill=(242, 242, 242), font=schrift(54))
        for hell in (0, 1):
            y = y0 + KOPF + hell * KH; tx = (0x3A, 0x3A, 0x3C) if hell else (0xBD, 0xBA, 0xB7)
            d.rectangle((x0, y, x0 + KB - 1, y + KH - 1), fill=(0xE9, 0xE9, 0xEA) if hell else (0x18, 0x18, 0x19))
            z = v2_glatt(320) if i == 1 else gross(ZEICHEN[i](64), 5)
            b.paste(z, (x0 + 30, y + 55), z)
            w = kombi(i, hell); w = w.resize((430, round(w.height * 430 / w.width)), Image.LANCZOS)
            b.paste(w, (x0 + 382, y + 115 - w.height // 2), w)
            for n, v, x in ((32, 4, 382), (16, 5, 538), (32, 1, 680), (16, 1, 752)):
                q = gross(ZEICHEN[i](n), v); b.paste(q, (x0 + x, y + 360 - q.height), q)
            for s, x in (("32 px", 408), ("16 px", 540), ("Original", 660)): d.text((x0 + x, y + 376), s, fill=tx, font=schrift(27))
    b.save(os.path.join(ORT, "uebersicht.png"))


if __name__ == "__main__":
    for i, f in enumerate(ZEICHEN):
        for n in (16, 32, 48, 256, 1024):
            b = f(n) if n < 64 or i == 1 else gross(f(64), n // 64)
            assert b.size == (n, n); b.save(os.path.join(ORT, f"v{i + 1}-{n}.png"))
        for hell, name in ((0, "dunkler-grund"), (1, "heller-grund")): kombi(i, hell).save(os.path.join(ORT, f"v{i + 1}-schriftzug-{name}.png"))
    uebersicht()
    print("fertig:", ORT)
