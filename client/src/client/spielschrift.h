// Die Schrift, mit der Minecraft Namen über Köpfe schreibt. Gelesen aus dem installierten Spiel, nichts davon liegt der Mod bei
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>
#include "../gemeinsam/dateien.h"

namespace spielschrift {

struct Zeichen { int links = 0, oben = 0, weiter = 0, b = 0, h = 0; std::vector<bool> p; };  // oben = Zeilen über der Grundlinie

constexpr int kFein = 20;  // so viele Pixel je Punkt der Schrift. In echter Größe (10) verschiebt Windows die Punkte

class Schrift {
public:
    Schrift() {
        std::wstring o = dateien::umgebung(L"JAVACLIENT_TESTORDNER").empty() ? L"" : dateien::umgebung(L"BASALT_PACKS");
        if (o.empty()) { o = dateien::modulPfad(nullptr); o = o.substr(0, o.find_last_of(L'\\')) + L"\\data\\resource_packs"; }
        const std::wstring datei = o + L"\\..\\fonts\\Mojangles.ttf";
        if (!dateien::gibtEs(datei) || !AddFontResourceExW(datei.c_str(), FR_PRIVATE, nullptr)) return;
        dc_ = CreateCompatibleDC(nullptr);
        const HFONT f = CreateFontW(-10 * kFein, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, NONANTIALIASED_QUALITY, 0, L"Mojangles");
        if (!dc_ || !f) return;
        SelectObject(dc_, f);
        wchar_t name[64]{};
        GetTextFaceW(dc_, 64, name);
        da_ = !wcscmp(name, L"Mojangles");  // sonst hat Windows eine andere genommen
    }
    // Leer, wenn die Schrift oder eins der Zeichen fehlt
    std::vector<const Zeichen*> holen(const std::string& s) {
        std::vector<const Zeichen*> r;
        if (!da_ || s.empty()) return r;
        std::wstring w(s.size(), 0);
        w.resize(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), static_cast<int>(w.size()))));
        for (wchar_t c : w) {
            auto q = zeichen_.find(c);
            if (q == zeichen_.end()) q = zeichen_.emplace(c, lies(c)).first;
            if (!q->second.weiter) return {};
            r.push_back(&q->second);
        }
        return r;
    }

private:
    Zeichen lies(wchar_t c) {
        Zeichen z;
        WORD nr = 0;
        if (GetGlyphIndicesW(dc_, &c, 1, &nr, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR || nr == 0xFFFF) return z;
        const MAT2 gleich{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
        GLYPHMETRICS m{};
        const DWORD n = GetGlyphOutlineW(dc_, c, GGO_BITMAP, &m, 0, nullptr, &gleich);
        if (n == GDI_ERROR || n > 65536) return z;
        std::vector<std::uint8_t> roh(n);
        if (n && GetGlyphOutlineW(dc_, c, GGO_BITMAP, &m, n, roh.data(), &gleich) == GDI_ERROR) return z;
        const int b = static_cast<int>(m.gmBlackBoxX), h = static_cast<int>(m.gmBlackBoxY), x0 = m.gmptGlyphOrigin.x, y0 = m.gmptGlyphOrigin.y;
        z.weiter = (m.gmCellIncX + kFein / 2) / kFein;
        if (!n) return z;  // Leerzeichen
        const size_t zeile = (static_cast<size_t>(b) + 31) / 32 * 4;
        if (zeile * static_cast<size_t>(h) > roh.size()) return {};
        z.b = 12; z.h = 12; z.links = -1; z.oben = 9;
        z.p.resize(144);
        for (int y = 0; y < z.h; ++y) for (int x = 0; x < z.b; ++x) {  // je Punkt seine Mitte
            const int px = (z.links + x) * kFein + kFein / 2 - x0, py = y0 - ((z.oben - y) * kFein - kFein / 2);
            if (px >= 0 && py >= 0 && px < b && py < h) z.p[static_cast<size_t>(y * z.b + x)] = roh[static_cast<size_t>(py) * zeile + static_cast<size_t>(px / 8)] >> (7 - px % 8) & 1;
        }
        return z;
    }
    HDC dc_ = nullptr;
    bool da_ = false;
    std::unordered_map<wchar_t, Zeichen> zeichen_;
};

}  // namespace spielschrift
