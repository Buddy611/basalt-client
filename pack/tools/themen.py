"""Farbthemen: einzige Quelle für Pack, Play-Bildschirm und Mod-Menü. Aufruf: python pack/tools/themen.py
schreibt client/src/client/erzeugt/themen.h. bauen.py färbt damit die Texturen (ein Ordner je Thema)."""
import os
# Kennung, Name im Menü, Akzentfarbe im Mod-Menü, Ton (0 = grau lassen), Stärke in Prozent
THEMEN = [
    ("basalt", "Basalt", 0xA6A3A0, 0x808080, 0),
    ("midnight", "Midnight", 0x4F8EFF, 0x4A78D8, 60),
    ("ocean", "Ocean", 0x22C5D8, 0x2E9DB0, 60),
    ("forest", "Forest", 0x34C77B, 0x3F9A62, 55),
    ("amethyst", "Amethyst", 0xA46BFF, 0x8A5CD6, 60),
    ("rose", "Rose", 0xF472B6, 0xC8588F, 50),
    ("crimson", "Crimson", 0xEF4444, 0xC44848, 55),
    ("sunset", "Sunset", 0xF59A3D, 0xC27A3C, 55),
]
HELL = 224  # so helle Farben (Schrift, weiße Kanten) bleiben, wie sie sind
KNOPF, KNOPF_DUNKEL = (111, 111, 111), (72, 73, 74)      # Flächen, neben denen die Marken unterscheidbar sein müssen
MARKE_RAUS = (170, 60, 56)   # gleich kMarkeRaus in design.h, bleibt in jedem Thema gleich
MARKE_EIMER = (176, 74, 68)  # gleich kMarkeEimer in design.h, bleibt in jedem Thema gleich
MARKE, MARKE_DUNKEL = (107, 111, 117), (72, 76, 82)      # wie BTN_CLIENT und BTN_CLIENT_DUNKEL in texturen_bauen.py


def rgb(v): return v >> 16 & 255, v >> 8 & 255, v & 255
def zahl(c): return c[0] << 16 | c[1] << 8 | c[2]


def toenen(c, thema):
    """Gleiche Rechnung wie design::toenen in themen.h, nur ganze Zahlen."""
    _, _, _, ton, staerke = thema
    if min(c) >= HELL or not staerke: return c
    staerke //= 3 if min(c) >= 180 else 2 if min(c) >= 130 else 1  # helle Flächen (Inventar) nur leicht färben, sonst grell
    t = rgb(ton); hell = (t[0] * 30 + t[1] * 59 + t[2] * 11) // 100
    return tuple(min(255, (v * (100 - staerke) + v * t[i] * staerke // hell) // 100) for i, v in enumerate(c))


def marken(thema):
    if not thema[4]: return MARKE, MARKE_DUNKEL
    a, b = toenen(KNOPF, thema), toenen(KNOPF_DUNKEL, thema)
    # weg von der eigenen Fläche, für das Auge kaum zu sehen
    return (a[0] - 4, a[1], a[2] + 6 if a[2] < 249 else a[2] - 6), (b[0], b[1] + 3, b[2] + 8)


def pruefen():
    nah = lambda a, b: all(abs(x - y) <= 2 for x, y in zip(a, b))
    for t in THEMEN:
        for f in [(v, v, v) for v in (111, 170, 84, 89, 44, 139, 55, 198, 85)] + [(72, 73, 74), (88, 88, 90), (49, 50, 51), (90, 91, 92), (110, 111, 113)]:
            for m in (*marken(t), MARKE, MARKE_DUNKEL):
                assert not nah(toenen(f, t), m), f"Thema {t[0]}: Fläche {f} sieht aus wie eine Marke"


def schreiben(ziel):
    z = ["// Erzeugt von pack/tools/themen.py, nicht von Hand ändern", "#pragma once", "namespace design {",
         "struct Thema { const char *id, *name; unsigned akzent, ton; int staerke; unsigned marke, markeDunkel; };",
         "constexpr Thema kThemen[]{"]
    for t in THEMEN:
        m, d = marken(t)
        z.append(f'    {{"{t[0]}", "{t[1]}", 0x{t[2]:06X}, 0x{t[3]:06X}, {t[4]}, 0x{zahl(m):06X}, 0x{zahl(d):06X}}},')
    z += ["};", f"constexpr int kThemenZahl = {len(THEMEN)};",
          "constexpr unsigned toenen(unsigned c, const Thema& t) {",
          "    const int v[3]{int(c >> 16 & 255), int(c >> 8 & 255), int(c & 255)}, w[3]{int(t.ton >> 16 & 255), int(t.ton >> 8 & 255), int(t.ton & 255)};",
          f"    if (!t.staerke || (v[0] >= {HELL} && v[1] >= {HELL} && v[2] >= {HELL})) return c;",
          "    const int klein = v[0] < v[1] ? (v[0] < v[2] ? v[0] : v[2]) : (v[1] < v[2] ? v[1] : v[2]), s = t.staerke / (klein >= 180 ? 3 : klein >= 130 ? 2 : 1);",
          "    const int hell = (w[0] * 30 + w[1] * 59 + w[2] * 11) / 100;",
          "    unsigned r = 0;",
          "    for (int i = 0; i < 3; ++i) { const int n = (v[i] * (100 - s) + v[i] * w[i] * s / hell) / 100; r = r << 8 | unsigned(n > 255 ? 255 : n); }",
          "    return r;", "}", "}  // namespace design", ""]
    open(ziel, "w", encoding="utf-8", newline="\n").write("\n".join(z))


pruefen()
if __name__ == "__main__":
    schreiben(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../client/src/client/erzeugt/themen.h"))
    print("themen.h geschrieben,", len(THEMEN), "Themen")
