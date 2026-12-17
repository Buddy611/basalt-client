// Minecrafts Liste der aktiven Packs, eine je Konto. Wurde ein Start nicht fertig, löscht Minecraft beim nächsten Start die ganze Liste
// („Global Resources Reset“). Nach einem Start ohne Client holt der Lader sie deshalb einmal zurück
#pragma once
#include <vector>
#include "dateien.h"

namespace packliste {

inline const std::string kPack = "b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10";  // wie in pack/tools/bauen.py

inline std::wstring nutzerOrdner() {
    const std::wstring test = dateien::umgebung(L"JAVACLIENT_TESTORDNER");
    return (test.empty() ? dateien::umgebung(L"APPDATA") + L"\\Minecraft Bedrock" : test) + L"\\Users";
}
inline std::vector<std::wstring> ordnerIn(const std::wstring& p) {
    std::vector<std::wstring> r;
    WIN32_FIND_DATAW d;
    HANDLE f = FindFirstFileW((p + L"\\*").c_str(), &d);
    if (f == INVALID_HANDLE_VALUE) return r;
    do if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && d.cFileName[0] != L'.') r.push_back(p + L"\\" + d.cFileName);
    while (FindNextFileW(f, &d));
    FindClose(f);
    return r;
}

inline std::wstring merker(const std::wstring& daten) { return daten + L"\\packlisten\\ohne-client.txt"; }
inline void ohneClient(const std::wstring& daten, bool ja) {
    if (ja) dateien::schreiben(merker(daten), "Letzter Start war ohne Client\n");
    else DeleteFileW(merker(daten).c_str());
}
// Ganz am Anfang jedes Starts, bevor Minecraft die Liste liest. Zurückgeholt wird nur eine ganz leere oder fehlende Liste:
// hat der Spieler Packs selbst geändert, bleibt es dabei
inline void pruefen(const std::wstring& daten) {
    const std::wstring ablage = daten + L"\\packlisten";
    CreateDirectoryW(ablage.c_str(), nullptr);
    const bool holen = dateien::gibtEs(merker(daten));
    for (auto& konto : ordnerIn(nutzerOrdner())) {
        const std::wstring mc = konto + L"\\games\\com.mojang\\minecraftpe", liste = mc + L"\\global_resource_packs.json", kopie = ablage + konto.substr(konto.find_last_of(L'\\')) + L".json";
        std::string s, k;
        const bool da = dateien::lesen(liste, s);
        if (da && s.find(kPack) != std::string::npos) {
            if (!dateien::lesen(kopie, k) || k != s) dateien::schreiben(kopie, s);
            continue;
        }
        if (holen && s.find('{') == std::string::npos && dateien::gibtEs(mc) && dateien::lesen(kopie, k)) {
            if (dateien::schreiben(liste, k)) dateien::log(daten, "Lader: Minecraft hatte die Packs zurückgesetzt, Liste wiederhergestellt");
        } else DeleteFileW(kopie.c_str());
    }
}

}  // namespace packliste
