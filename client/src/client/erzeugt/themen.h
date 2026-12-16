// Erzeugt von pack/tools/themen.py, nicht von Hand ändern
#pragma once
namespace design {
struct Thema { const char *id, *name; unsigned akzent, ton; int staerke; unsigned marke, markeDunkel; };
constexpr Thema kThemen[]{
    {"basalt", "Basalt", 0xA6A3A0, 0x808080, 0, 0x6B6F75, 0x484C52},
    {"midnight", "Midnight", 0x4F8EFF, 0x4A78D8, 60, 0x5271AE, 0x384D78},
    {"ocean", "Ocean", 0x22C5D8, 0x2E9DB0, 60, 0x408090, 0x2C5764},
    {"forest", "Forest", 0x34C77B, 0x3F9A62, 55, 0x4E8069, 0x35574A},
    {"amethyst", "Amethyst", 0xA46BFF, 0x8A5CD6, 60, 0x755FAA, 0x4E4275},
    {"rose", "Rose", 0xF472B6, 0xC8588F, 50, 0x8A5D7B, 0x5C4056},
    {"crimson", "Crimson", 0xEF4444, 0xC44848, 55, 0x9B5A60, 0x673E44},
    {"sunset", "Sunset", 0xF59A3D, 0xC27A3C, 55, 0x856852, 0x58473B},
};
constexpr int kThemenZahl = 8;
constexpr unsigned toenen(unsigned c, const Thema& t) {
    const int v[3]{int(c >> 16 & 255), int(c >> 8 & 255), int(c & 255)}, w[3]{int(t.ton >> 16 & 255), int(t.ton >> 8 & 255), int(t.ton & 255)};
    if (!t.staerke || (v[0] >= 224 && v[1] >= 224 && v[2] >= 224)) return c;
    const int klein = v[0] < v[1] ? (v[0] < v[2] ? v[0] : v[2]) : (v[1] < v[2] ? v[1] : v[2]), s = t.staerke / (klein >= 180 ? 3 : klein >= 130 ? 2 : 1);
    const int hell = (w[0] * 30 + w[1] * 59 + w[2] * 11) / 100;
    unsigned r = 0;
    for (int i = 0; i < 3; ++i) { const int n = (v[i] * (100 - s) + v[i] * w[i] * s / hell) / 100; r = r << 8 | unsigned(n > 255 ? 255 : n); }
    return r;
}
}  // namespace design
