"""Zeigt den echten Play-Bildschirm von Minecraft im Browser, mit nachgemachtem Spiel (attrappe.js).
Liest nur die Spieldateien auf diesem PC und schreibt nichts. Nur für Tests, nie verteilen.
Aufruf: python client/test/oreui/server.py   ->  http://127.0.0.1:65281/play/all   (mit ?original ohne unsere Änderung, mit ?werbung ohne Werbe-Ausblendung, ?thema=midnight in einer Farbe)"""
import json, mimetypes, pathlib, re, sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HIER = pathlib.Path(__file__).resolve().parent
DATEN = pathlib.Path(r"C:\XboxGames\Minecraft for Windows\Content\data")
ANHANG = HIER.parents[1] / "src" / "client" / "oreui_anhang.h"

sys.path.insert(0, str(HIER.parents[2] / "pack" / "tools"))
import themen


def texte():
    t = {}
    for d in (DATEN / "resource_packs/vanilla/texts/en_US.lang", DATEN / "resource_packs/oreui/texts/en_US.lang"):
        for z in d.read_text(encoding="utf-8-sig", errors="replace").splitlines():
            if "=" in z and not z.startswith("##"):
                k, w = z.split("=", 1); t[k] = w.split("\t#")[0].rstrip()
    return {k: w for k, w in t.items() if k.startswith("hbui.")}


class H(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        pfad = self.path.split("?")[0]
        if pfad == "/attrappe.js": d, art = (HIER / "attrappe.js").read_bytes(), "text/javascript"
        elif pfad == "/texte.js": d, art = ("window.TEXTE=" + json.dumps(texte())).encode(), "text/javascript"
        elif pfad.startswith("/hbui/"):
            q = (DATEN / "gui/dist" / pfad[1:]).resolve()
            if not q.is_file() or (DATEN / "gui/dist") not in q.parents: return self.send_error(404)
            d, art = q.read_bytes(), mimetypes.guess_type(q.name)[0] or "application/octet-stream"
            if q.suffix == ".css": d = re.sub(rb"ui://hbui/", b"/hbui/", d)
        else:
            s = (DATEN / "gui/dist/hbui/index.html").read_text(encoding="utf-8")
            an = "" if "original" in self.path else "".join(re.findall(r'R"BASALT\((.*?)\)BASALT"', ANHANG.read_text(encoding="utf-8"), re.S)).replace("@OHNE_WERBUNG@", "false" if "werbung" in self.path else "true")
            for t in themen.THEMEN:
                if f"thema={t[0]}" in self.path:
                    stil, rest = an.split("</style>", 1)
                    an = re.sub(r"#([0-9a-f]{6})", lambda m: "#%06x" % themen.zahl(themen.toenen(themen.rgb(int(m[1], 16)), t)), stil) + "</style>" + rest
            s = s.replace("<head>", '<head><script src="/texte.js"></script><script src="/attrappe.js"></script>').replace("</body>", an + "</body>")
            d, art = s.encode(), "text/html; charset=utf-8"
        self.send_response(200); self.send_header("Content-Type", art); self.send_header("Content-Length", str(len(d))); self.end_headers(); self.wfile.write(d)


ThreadingHTTPServer(("127.0.0.1", 65281), H).serve_forever()
