"""Klickt im echten Installer-Fenster durch: installieren, entfernen mit Rückfrage. Nachgebaute Ordner, eigener Server.
Bilder landen in client/build/testdaten. Vorher teilen/bauen.py ausführen."""
import ctypes, functools, http.server, os, pathlib, subprocess, tempfile, threading, time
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
p = subprocess.Popen([os.path.abspath("teilen/build/Basalt Client Installer.exe")], env=dict(os.environ, BC_QUELLE=f"http://127.0.0.1:{s.server_port}", BC_SPIEL=str(spiel), BC_DATEN=str(t / "daten"), BC_LINKS=str(t / "links.txt")))
time.sleep(2.5)
h = u.FindWindowW("BasaltClientInstaller", None)
assert h, "kein Fenster"
u.SetWindowPos.argtypes = [ctypes.c_void_p, ctypes.c_void_p] + [ctypes.c_int] * 4 + [w.UINT]
u.SetWindowPos(h, None, -3000, 0, 0, 0, 0x15)  # aus dem Bild: sonst klickt jemand aus Versehen hinein
r = w.RECT(); u.GetClientRect(h, r); mal = r.right // 720
print("Innenmaß", r.right, r.bottom, "Stufe", mal)

def klick(x, y):
    l = (y * mal) << 16 | x * mal
    u.PostMessageW(h, 0x200, 0, l); u.PostMessageW(h, 0x201, 1, l); u.PostMessageW(h, 0x202, 0, l); time.sleep(1.5)
def druecke(x, y, x2, y2):  # auf der ersten Stelle drücken, auf der zweiten loslassen
    a, b = (y * mal) << 16 | x * mal, (y2 * mal) << 16 | x2 * mal
    u.PostMessageW(h, 0x200, 0, a); u.PostMessageW(h, 0x201, 1, a); u.PostMessageW(h, 0x200, 1, b); u.PostMessageW(h, 0x202, 0, b); time.sleep(.3)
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
    if not gut: bild("ifehler"); print("   Fenster vorn:", u.GetForegroundWindow() == h, "Reste:", [x.name for x in spiel.rglob("*")])
    ok = ok and gut; print("   ok:" if gut else "   FEHLER:", was)
bild("i1")
druecke(360, 330, 360, 150); druecke(360, 150, 360, 330); time.sleep(.5); soll("daneben losgelassen zählt nicht", not (spiel / "javaclient").exists())
druecke(360, 330, 360, 330); time.sleep(.7); bild("i5"); u.PostMessageW(h, 0x10, 0, 0); klick(681, 35)
soll("schließt nicht mitten im Installieren", p.poll() is None); time.sleep(4); soll("Install installiert", (spiel / "javaclient/client.dll").exists() and (spiel / "wtsapi32.dll").exists()); bild("i2")
klick(630, 430); soll("ein Klick auf Uninstall fragt nur nach", (spiel / "wtsapi32.dll").exists()); bild("i3")
klick(360, 150); klick(630, 430); soll("Klick daneben nimmt die Rückfrage zurück", (spiel / "wtsapi32.dll").exists())
klick(630, 430); soll("zweiter Klick entfernt", not (spiel / "wtsapi32.dll").exists() and not (spiel / "javaclient").exists()); bild("i4")
klick(80, 430); klick(250, 430)
soll("jeder Link öffnet genau einmal", (t / "links.txt").read_text().split() == ["https://github.com/Buddy611/basalt-client", "https://github.com/Buddy611/basalt-client/issues"])
druecke(681, 35, 681, 35)
soll("X schließt das Fenster", p.wait(5) == 0)
print("Testordner:", t.name)
raise SystemExit(0 if ok else 1)
