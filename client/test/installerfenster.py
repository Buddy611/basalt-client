"""Klickt im echten Fenster durch: Installer, dann Launcher mit Skins und Farbthema. Nachgebaute Ordner, eigener Server.
Bilder landen in client/build/testdaten. Vorher teilen/bauen.py ausführen."""
import ctypes, functools, http.server, json, os, pathlib, shutil, subprocess, tempfile, threading, time
from ctypes import wintypes as w
from PIL import Image
os.chdir(pathlib.Path(__file__).parents[2])
u, g = ctypes.windll.user32, ctypes.windll.gdi32
u.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
u.FindWindowW.restype = u.GetDC.restype = g.CreateCompatibleDC.restype = g.CreateCompatibleBitmap.restype = ctypes.c_void_p
u.FindWindowW.argtypes = [w.LPCWSTR, w.LPCWSTR]
u.GetDC.argtypes = [ctypes.c_void_p]
u.PostMessageW.argtypes = [ctypes.c_void_p, w.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
u.PrintWindow.argtypes = [ctypes.c_void_p, ctypes.c_void_p, w.UINT]
u.GetWindowRect.argtypes = u.GetClientRect.argtypes = [ctypes.c_void_p, ctypes.POINTER(w.RECT)]
g.CreateCompatibleDC.argtypes = [ctypes.c_void_p]
g.CreateCompatibleBitmap.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]
g.SelectObject.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
g.GetDIBits.argtypes = [ctypes.c_void_p, ctypes.c_void_p, w.UINT, w.UINT, ctypes.c_void_p, ctypes.c_void_p, w.UINT]

class Still(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
    def copyfile(self, q, ziel):  # langsam, damit der Fortschritt zu sehen ist
        while b := q.read(65536): ziel.write(b); time.sleep(.06)
t = pathlib.Path(tempfile.mkdtemp(prefix="basalt-test-"))
spiel, konto = t / "spiel", t / "daten/Users/1/games/com.mojang/minecraftpe"
spiel.mkdir(); konto.mkdir(parents=True); (t / "daten/Users/Shared/games/com.mojang").mkdir(parents=True); (konto / "options.txt").touch()
s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Still, directory="teilen/build"))
threading.Thread(target=s.serve_forever, daemon=True).start()
u.FindWindowExW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, w.LPCWSTR, w.LPCWSTR]; u.FindWindowExW.restype = ctypes.c_void_p
u.SetWindowPos.argtypes = [ctypes.c_void_p, ctypes.c_void_p] + [ctypes.c_int] * 4 + [w.UINT]
exe, launcher = os.path.abspath("teilen/build/Basalt Client Installer.exe"), t / "launcher/Basalt Client.exe"
umwelt = dict(os.environ, BC_QUELLE=f"http://127.0.0.1:{s.server_port}", BC_SPIEL=str(spiel), BC_DATEN=str(t / "daten"), BC_LINKS=str(t / "links.txt"), BC_WAEHLE=str(t / "Mein Skin!.png"))
def eigenes(pid):  # nur unser Fenster, nie der Launcher, den der Nutzer gerade offen hat
    f, nr = None, w.DWORD()
    while f := u.FindWindowExW(None, f, "BasaltClientInstaller", None):
        u.GetWindowThreadProcessId(ctypes.c_void_p(f), ctypes.byref(nr))
        if nr.value == pid: return f
    return None
def oeffne(datei, mehr={}):
    global p, h, mal
    p = subprocess.Popen([str(datei)], env=umwelt | mehr)
    for _ in range(60):
        time.sleep(.1)
        if h := eigenes(p.pid): break
    assert h, "kein Fenster"
    u.SetWindowPos(h, None, -3000, 0, 0, 0, 0x15)  # aus dem Bild: sonst klickt jemand aus Versehen hinein
    time.sleep(1.5)
    r = w.RECT(); u.GetClientRect(h, r); mal = max(1, r.right // 720)
    print("Innenmaß", r.right, r.bottom, "Stufe", mal)

def druecke(x, y, x2, y2, dann=.3):  # auf der ersten Stelle drücken, auf der zweiten loslassen
    a, b = (y * mal) << 16 | x * mal, (y2 * mal) << 16 | x2 * mal
    u.PostMessageW(h, 0x200, 0, a); u.PostMessageW(h, 0x201, 1, a); u.PostMessageW(h, 0x200, 1, b); u.PostMessageW(h, 0x202, 0, b); time.sleep(dann)
def klick(x, y, dann=.8): druecke(x, y, x, y, dann)
def bild(name):
    r = w.RECT(); u.GetWindowRect(h, r); b, hh = r.right - r.left, r.bottom - r.top
    dc = u.GetDC(None); m = g.CreateCompatibleDC(dc); bm = g.CreateCompatibleBitmap(dc, b, hh); g.SelectObject(m, bm)
    u.PrintWindow(h, m, 2)
    kopf = (ctypes.c_uint32 * 10)(40, b, (-hh) & 0xFFFFFFFF, 1 | 32 << 16, 0, 0, 0, 0, 0, 0); roh = ctypes.create_string_buffer(b * hh * 4)
    g.GetDIBits(m, bm, 0, hh, roh, kopf, 0)
    Image.frombuffer("RGB", (b, hh), roh.raw, "raw", "BGRX", 0, 1).save(f"client/build/testdaten/{name}.png")
ok = True
def soll(was, gut):
    global ok
    if not gut: bild("ffehler"); print("   Reste:", [x.name for x in spiel.rglob("*")])
    ok = ok and gut; print("   ok:" if gut else "   FEHLER:", was)
lader, zeilen = spiel / "wtsapi32.dll", lambda: (konto / "options.txt").read_text()

print("== Installer")
oeffne(exe); bild("f1")
druecke(460, 290, 460, 150); druecke(460, 150, 460, 290); soll("daneben losgelassen zählt nicht", not (spiel / "javaclient").exists())
druecke(460, 290, 460, 290, 1); bild("f5"); u.PostMessageW(h, 0x10, 0, 0); klick(681, 35)
soll("schließt nicht mitten im Installieren", p.poll() is None); time.sleep(4); soll("Install installiert", (spiel / "javaclient/client.dll").exists() and lader.exists()); bild("f2")
klick(620, 452); soll("ein Klick auf Uninstall fragt nur nach", lader.exists()); bild("f3")
klick(460, 150); klick(620, 452); soll("Klick daneben nimmt die Rückfrage zurück", lader.exists())
eigen = t / "daten/javaclient"; (eigen / "karten/Welt").mkdir(parents=True); (eigen / "profile.json").write_text("{}"); (eigen / "karten/Welt/a.karte").write_text("x")
klick(250, 340); bild("f3a"); klick(620, 452); bild("f3b"); soll("mit Haken kommt noch eine letzte Frage", lader.exists() and eigen.exists())
klick(250, 340); klick(250, 340); klick(620, 452, .05); klick(620, 452); soll("ein Doppelklick beantwortet sie nicht", lader.exists() and eigen.exists())
klick(620, 452, 1.5); soll("danach ist alles weg, nur unser Ordner", not lader.exists() and not (spiel / "javaclient").exists() and not eigen.exists() and (konto / "options.txt").exists()); bild("f4")
klick(310, 452); klick(465, 452)
soll("jeder Link öffnet genau einmal", (t / "links.txt").read_text().split() == ["https://github.com/Buddy611/basalt-client", "https://github.com/Buddy611/basalt-client/issues"])
druecke(681, 35, 681, 35); soll("X schließt das Fenster", p.wait(5) == 0)

print("== Installer gibt an den Launcher ab")
oeffne(exe, {"BC_LAUNCHER": str(t / "launcher")}); klick(460, 290)
for _ in range(100):  # wartet nur so lange wie nötig, bei vollem PC dauert das Laden länger
    if p.poll() is not None: break
    time.sleep(.15)
if p.poll() is None: print("   hängt:", not u.SendMessageTimeoutW(ctypes.c_void_p(h), 0, 0, 0, 2, 2000, None)); p.kill()
soll("installiert, öffnet den Launcher und schließt sich", p.wait(5) == 0 and launcher.exists() and (t / "links.txt").read_text().count("Basalt Client.exe") == 1)
print("== Launcher")
launcher.parent.mkdir(exist_ok=True); shutil.copy(exe, launcher)
Image.effect_noise((64, 64), 90).convert("RGBA").save(t / "Mein Skin!.png")
vorher = "game_skintypefull:c18e65aa-7b21-4637-9b63-8ad63622ef01_Alex"
(konto / "options.txt").write_text("a:1\n" + vorher + "\nz:2\n")
aus = subprocess.run([exe, "--install"], env=umwelt, capture_output=True).returncode; soll("Mod für den Launcher installiert", aus == 0 and lader.exists())
(t / "daten/javaclient").mkdir(parents=True, exist_ok=True); (t / "daten/javaclient/spielername.json").write_text('{"1": "Buddy Ingame", "2": "Falsch"}')
oeffne(launcher, {"BC_LAUNCHER": str(t / "launcher")}); bild("n1")
toene = lambda: {q.name for q in (t / "daten").glob("ton-*.wav")}
klick(840, 508, 1.5); soll("Schalter aus", not lader.exists()); klick(840, 508, 1.5); soll("Schalter an", lader.exists())
klick(50, 298, .05); bild("n1a"); time.sleep(.5); bild("n1b"); soll("Seite rutscht herein", Image.open("client/build/testdaten/n1a.png").tobytes() != Image.open("client/build/testdaten/n1b.png").tobytes()); klick(50, 122)
(t / "links.txt").unlink(); klick(540, 508, 1.5); soll("Play öffnet Minecraft genau einmal", (t / "links.txt").read_text().count("MinecraftUWP") == 1)
druecke(540, 300, 640, 300); bild("n2")
d = t / "daten/javaclient"; opt = lambda n: f"a:1\n{vorher}\naudio_main:{n}\nz:2\n"
teil = lambda n, th: {"teile": {"fps": {"an": n}}, "aussehen": {"thema": th, "farbe": 1}, "serverSicher": False}
d.mkdir(exist_ok=True); (d / "einstellungen.json").write_text(json.dumps(teil(True, "rose") | {"fremd": 7}))
(d / "profile.json").write_text(json.dumps({"aktiv": "Eins", "mitMinecraft": True, "liste": [{"name": "Eins", "client": teil(False, "basalt"), "minecraft": {"audio_main": "0.1"}, "basaltUi": False}, {"name": "Zwei", "client": teil(False, "forest"), "minecraft": {"audio_main": "0.9", "a": "9"}, "basaltUi": False}]}))
(konto / "options.txt").write_text(opt("0.5")); (t / "links.txt").unlink()
lies = lambda n: json.loads((d / n).read_text()); packs = lambda: "b0dd71c1" in (konto / "global_resource_packs.json").read_text()
soll("Basalt UI vorher an", packs())
klick(200, 508); bild("n8"); klick(414, 440, 2.5); bild("n9"); w1 = lies("profile.json")
soll("Profil gewählt und gleich gestartet", w1["aktiv"] == "Zwei" and "MinecraftUWP" in (t / "links.txt").read_text())
soll("Einstellungen des Profils eingetragen, Fremdes bleibt", lies("einstellungen.json") == teil(False, "forest") | {"fremd": 7} and (konto / "options.txt").read_text() == opt("0.9") and not packs())
soll("altes Profil hat den letzten Stand", w1["liste"][0] == {"name": "Eins", "client": teil(True, "rose"), "minecraft": {"audio_main": "0.5"}, "basaltUi": True})
klick(840, 508, 1.5); klick(200, 508); klick(250, 396); klick(840, 508, 1.5)  # aus, Profil Eins, an
soll("Wechsel bei ausgeschalteter Mod", lies("profile.json")["aktiv"] == "Eins" and packs() and lader.exists() and (konto / "options.txt").read_text() == opt("0.5"))
klick(50, 210); bild("na"); klick(200, 210); bild("nb"); klick(840, 112); soll("Reiter Profiles: Use wechselt", lies("profile.json")["aktiv"] == "Zwei" and not packs()); bild("nc")
(t / "links.txt").unlink(missing_ok=True); klick(200, 152); klick(906, 112, 2.5); soll("Reiter Profiles: Play startet damit", lies("profile.json")["aktiv"] == "Eins" and packs() and (t / "links.txt").exists())
klick(200, 508); klick(250, 352); soll("kein Profil: alles bleibt eingestellt", lies("profile.json")["aktiv"] == "" and lies("einstellungen.json")["aussehen"]["thema"] == "rose")
nr = "9274d331-b8c9-4112-a968-ce4845bd1a95"; ablage = konto.parent / "custom_skins" / (nr + ".png"); ablage.parent.mkdir(exist_ok=True)
Image.new("RGBA", (64, 64), (90, 60, 30, 255)).save(ablage); alt = ablage.read_bytes(); skin = t / "daten/javaclient/skins/Mein Skin.png"
(konto / "options.txt").write_text("a:1\n" + vorher + "\nz:2\n")
klick(50, 298); klick(196, 150); soll("Skin hinzugefügt", skin.exists()); bild("n3a"); klick(820, 428); soll("ohne selbst geladenen Skin geht Wear nicht", ablage.read_bytes() == alt)
gewaehlt = "a:1\ngame_skintypefull:aaaaaaaa-7b21-4637-9b63-8ad63622ef01_" + nr + "\nz:2\n"; (konto / "options.txt").write_text(gewaehlt)
klick(50, 298); klick(464, 150); klick(820, 428); bild("n3"); soll("Skin getragen, Einstellungen unberührt", ablage.read_bytes() == skin.read_bytes() and (konto / "options.txt").read_text() == gewaehlt)
klick(330, 150); klick(820, 428); soll("Minecraft-Skin zurück", ablage.read_bytes() == alt)
klick(464, 150); klick(820, 428); klick(820, 476); soll("Entfernen holt den alten Skin zurück", ablage.read_bytes() == alt and not skin.exists())
klick(196, 150); klick(820, 428); soll("noch einmal getragen", ablage.read_bytes() == skin.read_bytes())
Image.new("RGB", (100, 80)).save(t / "Mein Skin!.png"); klick(196, 150); bild("n4"); soll("falsches Bild abgelehnt", len(list((t / "daten/javaclient/skins").glob("*.png"))) == 1)
so = t / "daten/javaclient/skins"; (so / "PvP Skins").mkdir()
for n, f in (("Rot", (200, 30, 30, 255)), ("Zu langer Name für Minecraft!", (30, 200, 30, 255)), ("Mein Skin", (30, 30, 200, 255))): Image.new("RGBA", (64, 64), f).save(so / "PvP Skins" / (n + ".png"))
klick(50, 210); klick(50, 298); bild("n4a"); da = {q.name for q in (so / "PvP Skins").iterdir()}; soll("Ordner: Namen, die Minecraft nicht nimmt oder die es schon gibt, werden geändert", da == {"Rot.png", "Zu langer Name f.png", "Mein Skin 2.png"} or print(da))
klick(464, 150); bild("n4b"); klick(464, 150); klick(820, 428); bild("n4c"); soll("Skin aus dem Ordner getragen", ablage.read_bytes() in [q.read_bytes() for q in (so / "PvP Skins").iterdir()])
Image.new("RGBA", (64, 64), (9, 9, 9, 255)).save(t / "Mein Skin!.png"); klick(196, 150); soll("Hinzufügen landet im offenen Ordner", len(list((so / "PvP Skins").iterdir())) == 4)
n = (t / "links.txt").read_text().count("skins"); klick(590, 38); soll("Open Folder öffnet den Ordner", (t / "links.txt").read_text().count("PvP Skins") == n + 1)
klick(330, 150); bild("n4d")
(t / "daten/javaclient/einstellungen.json").write_text('{"teile":{"fps":{"an":true}},"aussehen":{"thema":"basalt","farbe":1,"rund":3}}')
klick(50, 474); klick(630, 144); e = json.loads((t / "daten/javaclient/einstellungen.json").read_text())
soll("Theme gespeichert, Rest gleich", e == {"teile": {"fps": {"an": True}}, "aussehen": {"thema": "ocean" if e["aussehen"]["farbe"] == 0x22C5D8 else "?", "farbe": e["aussehen"]["farbe"], "rund": 3}}); print("   ", e["aussehen"]); bild("n5")
klick(50, 386); bild("n6"); klick(50, 474)
soll("Launcher bleibt still", not toene())
klick(840, 490); soll("Feedback öffnet den Eintrag auf GitHub", "/issues/new?title=Feedback" in (t / "links.txt").read_text())
klick(740, 378); soll("Uninstall fragt nach", lader.exists()); klick(740, 378, 2); soll("Uninstall entfernt die Mod, alter Skin ist zurück, eigene Daten bleiben", not lader.exists() and ablage.read_bytes() == alt and (d / "profile.json").exists() and any(so.rglob("*.png"))); bild("n7")
u.PostMessageW(h, 0x10, 0, 0); soll("schließt", p.wait(5) == 0)
subprocess.run([exe, "--install"], env=umwelt, capture_output=True); shutil.copy(exe, launcher); oeffne(launcher, {"BC_LAUNCHER": str(t / "launcher")})
klick(50, 474); klick(740, 378); klick(136, 424); klick(740, 378); bild("n8a"); soll("Launcher: letzte Frage", lader.exists() and d.exists()); klick(740, 378, 2); klick(50, 298); bild("n8b")
soll("Launcher: auch alle Daten weg", not lader.exists() and not d.exists() and (konto / "options.txt").exists()); u.PostMessageW(h, 0x10, 0, 0); p.wait(5)
print("Testordner:", t.name)
raise SystemExit(0 if ok else 1)
