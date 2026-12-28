"""Zeichnet alle Pack-Texturen selbst (keine Dateien aus Java oder Bedrock kopiert).

Farben an eigenen Screenshots gemessen. Aufruf:  python pack/tools/texturen_bauen.py
"""
import json
from pathlib import Path
from themen import MARKE_EIMER, MARKE_RAUS
from PIL import Image

PACK = Path(__file__).resolve().parents[1]

# ---- Farben (gemessen) -------------------------------------------------------
BTN_FLAECHE = (111, 111, 111, 255)      # #6F6F6F  Button-Fläche
BTN_CLIENT = (107, 111, 117, 255)       # Knopf „Basalt Client“: an genau diesem Ton erkennt die Mod den Klick (kMarke in design.h)
BTN_CLIENT_DUNKEL = (72, 76, 82, 255)    # derselbe Knopf im Escape-Menü (kMarkeDunkel in design.h)
# Grau und Schwarz wie im Social-Menü von Bedrock
GRAU, GRAU_HOVER, GRAU_GEDRUECKT, GRAU_AUS = (72, 73, 74, 255), (88, 88, 90, 255), (49, 50, 51, 255), (49, 50, 51, 255)
GRAU_KANTE = (90, 91, 92, 255)
BTN_HELL = (170, 170, 170, 255)         # #AAAAAA  Kante oben/links
BTN_DUNKEL_UNTEN = (84, 84, 84, 255)    # #545454  2 Zeilen unten
BTN_DUNKEL_RECHTS = (89, 89, 89, 255)   # #595959  1 Spalte rechts
BTN_AUS = (44, 44, 44, 255)             # #2C2C2C  deaktiviert / Slider-Hintergrund
SLOT_FLAECHE = (139, 139, 139, 255)     # #8B8B8B
SLOT_DUNKEL = (55, 55, 55, 255)         # #373737  oben/links
SLOT_HELL = (255, 255, 255, 255)        # #FFFFFF  unten/rechts
FENSTER = (198, 198, 198, 255)          # #C6C6C6
FENSTER_HELL = (255, 255, 255, 255)
FENSTER_DUNKEL = (85, 85, 85, 255)      # #555555
SCHWARZ = (0, 0, 0, 255)
LEER = (0, 0, 0, 0)


def speichern(pack: str, name: str, bild: Image.Image, nineslice=None):
    ziel = PACK / pack / "textures" / "ui"
    ziel.mkdir(parents=True, exist_ok=True)
    bild.save(ziel / f"{name}.png")
    if nineslice is not None:
        (ziel / f"{name}.json").write_text(
            json.dumps({"nineslice_size": nineslice, "base_size": list(bild.size)}, indent=2) + "\n",
            encoding="utf-8")


def java_button_innen(flaeche=BTN_FLAECHE) -> Image.Image:
    """Innenteil eines Java-Buttons (der 1-px-Rand kommt aus Bedrocks focus_border)."""
    w, h = 8, 8
    im = Image.new("RGBA", (w, h), flaeche)
    for x in range(w):
        im.putpixel((x, 0), BTN_HELL)
    for y in range(h):
        im.putpixel((0, y), BTN_HELL)
    for y in range(h - 2):
        im.putpixel((w - 1, y), BTN_DUNKEL_RECHTS)
    for y in (h - 2, h - 1):
        for x in range(w):
            im.putpixel((x, y), BTN_DUNKEL_UNTEN)
    im.putpixel((w - 1, 0), flaeche)      # Ecke oben rechts
    im.putpixel((0, h - 2), flaeche)      # Ecke unten links
    return im


def grauer_button(flaeche, kante) -> Image.Image:
    """Flacher grauer Button mit einer helleren Linie rundum (der schwarze Rand kommt aus focus_border)."""
    im = Image.new("RGBA", (8, 8), kante)
    im.paste(flaeche, (1, 1, 7, 7))
    return im


def flach(farbe, groesse=(2, 2)) -> Image.Image:
    return Image.new("RGBA", groesse, farbe)


def java_slot() -> Image.Image:
    """18x18-Slot als 5x5-Nineslice: oben/links dunkel, unten/rechts weiß."""
    im = Image.new("RGBA", (5, 5), SLOT_FLAECHE)
    for i in range(5):
        im.putpixel((i, 0), SLOT_DUNKEL)
        im.putpixel((0, i), SLOT_DUNKEL)
        im.putpixel((i, 4), SLOT_HELL)
        im.putpixel((4, i), SLOT_HELL)
    im.putpixel((4, 0), SLOT_FLAECHE)
    im.putpixel((0, 4), SLOT_FLAECHE)
    return im


def java_fenster() -> Image.Image:
    """Container-Fenster 16x16, Nineslice 4: runde Ecken, 2 px hell oben/links, 2 px dunkel unten/rechts."""
    n = 16
    im = Image.new("RGBA", (n, n), FENSTER)
    for i in range(n):  # schwarzer Rand
        im.putpixel((i, 0), SCHWARZ); im.putpixel((i, n - 1), SCHWARZ)
        im.putpixel((0, i), SCHWARZ); im.putpixel((n - 1, i), SCHWARZ)
    for i in range(1, n - 1):  # helle Kante 2 px
        for d in (1, 2):
            im.putpixel((i, d), FENSTER_HELL); im.putpixel((d, i), FENSTER_HELL)
    for i in range(1, n - 1):  # dunkle Kante 2 px
        for d in (n - 2, n - 3):
            im.putpixel((i, d), FENSTER_DUNKEL); im.putpixel((d, i), FENSTER_DUNKEL)
    # runde Ecken (1 px Radius wie Java)
    for (x, y) in [(0, 0), (n - 1, 0), (0, n - 1), (n - 1, n - 1)]:
        im.putpixel((x, y), LEER)
    for (x, y) in [(1, 1), (n - 2, 1), (1, n - 2), (n - 2, n - 2)]:
        im.putpixel((x, y), SCHWARZ)
    # Übergänge oben rechts / unten links
    im.putpixel((n - 3, 1), FENSTER); im.putpixel((n - 3, 2), FENSTER)
    im.putpixel((1, n - 3), FENSTER); im.putpixel((2, n - 3), FENSTER)
    return im


def pack_icon(pack: str):
    """Eigenes Pack-Bild: Java-Button mit einfachem Zeichen, 16x16 auf 128 vergrößert."""
    im = Image.new("RGBA", (16, 16), SCHWARZ)
    im.paste(java_button_innen().resize((14, 14), Image.NEAREST), (1, 1))
    for x in range(1, 15):
        for y in range(1, 15):
            im.putpixel((x, y), BTN_HELL if x == 1 or y == 1 else
                        BTN_DUNKEL_UNTEN if y >= 13 else BTN_DUNKEL_RECHTS if x == 14 else BTN_FLAECHE)
    zeichen = {
        "kern": [(x, y) for y in (6, 9) for x in range(4, 12)],
        "hud": [(x, 10) for x in range(3, 10)] + [(x, 8) for x in range(3, 7)],
        "container": [(x, y) for x in (4, 5, 7, 8, 10, 11) for y in (5, 6, 8, 9)],
        "pause": [(x, y) for x in (5, 6, 9, 10) for y in range(4, 11)],
    }[pack]
    for punkt in zeichen:
        im.putpixel(punkt, SLOT_HELL)
    im.resize((128, 128), Image.NEAREST).save(PACK / pack / "pack_icon.png")


def eimer(zeigt: bool = False) -> Image.Image:
    """Mülleimer 16x16 für das Löschfeld im Kreativ-Inventar, selbst gezeichnet."""
    bild = ["................", "......kkkk......", "......k..k......", "..kkkkkkkkkkkk..", "..kwwwwwwwwwgk..", "..kkkkkkkkkkkk..", "...kwhhhhhhgk...", "...kwhkhkhkgk...", "...kwhkhkhkgk...",
            "...kwhkhkhkgk...", "...kwhkhkhkgk...", "...kwhkhkhkgk...", "...kwhkhkhkgk...", "...kwhhhhhhgk...", "...kggggggggk...", "...kkkkkkkkkk..."]
    ton = {".": (0, 0, 0, 0), "k": (30, 30, 31, 255), "w": (214, 214, 214, 255), "h": (160, 160, 160, 255), "g": (110, 110, 110, 255)}
    if zeigt: ton |= {".": (*MARKE_EIMER, 255), "h": (*MARKE_EIMER, 255)}  # daran erkennt die Mod den Klick
    im = Image.new("RGBA", (16, 16))
    for y, z in enumerate(bild):
        for x, c in enumerate(z): im.putpixel((x, y), ton[c])
    return im


def main():
    for pack in ("hud", "container", "pause"):  # das Bild von „kern“ ist das Logo (logo/einbauen.py)
        pack_icon(pack)
    btn = java_button_innen()
    neun = [1, 1, 1, 2]  # links, oben, rechts, unten
    for name in ["button_borderless_light", "button_borderless_lighthover",
                 "button_borderless_lightpressed", "button_borderless_lightpressednohover",
                 "button_borderless_dark", "button_borderless_darkhover",
                 "button_borderless_darkpressed", "button_borderless_darkpressednohover"]:
        speichern("kern", name, btn, neun)
    speichern("kern", "basalt_client_button", java_button_innen(BTN_CLIENT), neun)
    speichern("pause", "basalt_grau", grauer_button(GRAU, GRAU_KANTE), 1)
    speichern("pause", "basalt_grau_hover", grauer_button(GRAU_HOVER, (110, 111, 113, 255)), 1)
    speichern("pause", "basalt_grau_gedrueckt", grauer_button(GRAU_GEDRUECKT, GRAU), 1)
    speichern("pause", "basalt_grau_aus", flach(GRAU_AUS), 1)
    speichern("pause", "basalt_client_button_dunkel", grauer_button(BTN_CLIENT_DUNKEL, GRAU_KANTE), 1)
    speichern("kern", "disabledButtonNoBorder", flach(BTN_AUS), 1)
    # Titelleiste der älteren Menüs (Marketplace, Charakter, How to play …): dunkel wie im Play-Menü, unten eine schwarze Linie
    leiste = flach((30, 30, 31, 255), (3, 5)); leiste.paste((53, 53, 54, 255), (0, 0, 3, 1)); leiste.paste((0, 0, 0, 255), (0, 4, 3, 5))
    speichern("kern", "StoreTopBar", leiste, 1)
    speichern("kern", "StoreTopBarFiller", flach((30, 30, 31, 255)))
    speichern("container", "cell_image", java_slot(), 1)
    speichern("container", "highlight_slot", flach(SLOT_HELL, (1, 1)))
    speichern("container", "dialog_background_opaque", java_fenster(), 4)
    speichern("container", "basalt_eimer", eimer())
    speichern("pause", "basalt_raus", flach((*MARKE_RAUS, 255)))
    speichern("container", "basalt_eimer_hell", eimer(True))
    print("Texturen gebaut in", PACK)


if __name__ == "__main__":
    main()
