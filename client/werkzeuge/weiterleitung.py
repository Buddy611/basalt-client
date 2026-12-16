"""Erzeugt die Weiterleitungen des Laders aus den Funktionsnamen der echten wtsapi32.dll.
Aufruf: python weiterleitung.py <ziel.cpp>"""
import os
import struct
import sys

quelle = os.path.join(os.environ["SystemRoot"], "System32", "wtsapi32.dll")
d = open(quelle, "rb").read()
pe = struct.unpack_from("<I", d, 0x3C)[0]
anzahl, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
sek = [struct.unpack_from("<IIII", d, pe + 24 + opt + 40 * i + 8) for i in range(anzahl)]


def ort(rva):
    for groesse, va, roh, offen in sek:
        if va <= rva < va + max(groesse, roh):
            return rva - va + offen
    raise ValueError(hex(rva))


exp = ort(struct.unpack_from("<I", d, pe + 24 + 112)[0])
n, tabelle = struct.unpack_from("<I", d, exp + 24)[0], struct.unpack_from("<I", d, exp + 32)[0]
namen = []
for i in range(n):
    p = ort(struct.unpack_from("<I", d, ort(tabelle) + 4 * i)[0])
    namen.append(d[p:d.index(b"\0", p)].decode("ascii"))
assert "WTSRegisterSessionNotification" in namen and "WTSUnRegisterSessionNotification" in namen

ziel = quelle[:-4].replace("\\", "\\\\")
with open(sys.argv[1], "w", encoding="ascii", newline="\n") as f:
    f.write("// erzeugt von werkzeuge/weiterleitung.py\n")
    for name in namen:
        f.write(f'#pragma comment(linker, "/export:{name}=\\"{ziel}.{name}\\"")\n')
print(f"{len(namen)} Weiterleitungen")
