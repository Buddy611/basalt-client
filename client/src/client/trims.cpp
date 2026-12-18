#include "trims.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#include "itembilder.h"

namespace trims {
const Material kMaterial[kMaterialien]{{"None", "", "", ""}, {"Leather", "leather", "", "leather"}, {"Chainmail", "chain", "", "chainmail"}, {"Copper", "copper", "copper", "copper"}, {"Iron", "iron", "iron", "iron"}, {"Gold", "gold", "gold", "golden"},
    {"Diamond", "diamond", "diamond", "diamond"}, {"Netherite", "netherite", "netherite", "netherite"}, {"Turtle", "turtle", "", "turtle"}};
const Muster kMuster[kMusterZahl]{{"None", "", ""}, {"Bolt", "bolt", "Trial Chambers"}, {"Coast", "coast", "Shipwreck"}, {"Dune", "dune", "Desert Pyramid"}, {"Eye", "eye", "Stronghold"}, {"Flow", "flow", "Trial Chambers, ominous vault"}, {"Host", "host", "Trail Ruins"},
    {"Raiser", "raiser", "Trail Ruins"}, {"Rib", "rib", "Nether Fortress"}, {"Sentry", "sentry", "Pillager Outpost"}, {"Shaper", "shaper", "Trail Ruins"}, {"Silence", "silence", "Ancient City, rare"}, {"Snout", "snout", "Bastion Remnant"},
    {"Spire", "spire", "End City"}, {"Tide", "tide", "Elder Guardian"}, {"Vex", "vex", "Woodland Mansion"}, {"Ward", "ward", "Ancient City"}, {"Wayfinder", "wayfinder", "Trail Ruins"}, {"Wild", "wild", "Jungle Temple"}};
const Farbe kFarbe[kFarben]{{"Amethyst", "amethyst", "amethyst_shard"}, {"Copper", "copper", "copper_ingot"}, {"Diamond", "diamond", "diamond"}, {"Emerald", "emerald", "emerald"}, {"Gold", "gold", "gold_ingot"}, {"Iron", "iron", "iron_ingot"},
    {"Lapis", "lapis", "lapis_lazuli"}, {"Netherite", "netherite", "netherite_ingot"}, {"Quartz", "quartz", "quartz"}, {"Redstone", "redstone", "redstone"}, {"Resin", "resin", "resin_brick"}};
namespace {
using Bild = itembilder::Textur;
enum class Da { Ja, Wartet };
Da hole(const std::string& pfad, const Bild*& aus) {
    static std::map<std::string, Bild> alle;  // bleibt, es sind höchstens ein paar Dutzend kleine Bilder
    auto& b = alle[pfad];
    if (b.p.empty()) {
        const auto s = itembilder::textur(pfad, b);
        if (s == itembilder::Stand::Fehlt) throw std::runtime_error("armor pictures not found in the game");
        if (s == itembilder::Stand::Wartet) return Da::Wartet;
    }
    aus = &b;
    return Da::Ja;
}
// Rüstung mit Besatz als ein Bild, 64 x 32. Der Besatz ist grau, jede Graustufe steht für eine Farbe der Palette
bool zusammen(const Stueck& s, bool beine, Bild& aus) {
    const Material& m = kMaterial[s.material];
    const Bild *r = nullptr, *t = nullptr, *grau = nullptr, *farbe = nullptr;
    bool da = hole(std::string("textures/models/armor/") + m.datei + (beine ? "_2" : "_1"), r) == Da::Ja;
    if (s.muster) {
        const std::string p = kFarbe[s.farbe].palette;
        da &= hole(std::string("textures/trims/") + kMuster[s.muster].datei + (beine ? "_leggings" : ""), t) == Da::Ja;
        da &= hole("textures/trims/color_palettes/trim_palette", grau) == Da::Ja;
        da &= hole("textures/trims/color_palettes/" + p + (p == m.palette ? "_darker" : ""), farbe) == Da::Ja;
    }
    if (!da) return false;
    aus = *r;
    if (std::string(m.datei) == "leather") for (auto& f : aus.p) {  // Leder ist grau gespeichert, fast durchsichtige Punkte sind schon gefärbt
        const unsigned a = f >> 24;
        if (a == 255) f = 0xFF000000u | (f & 255) * 160 / 255 | (f >> 8 & 255) * 101 / 255 << 8 | (f >> 16 & 255) * 64 / 255 << 16;
        else if (a) f |= 0xFF000000u;
    }
    if (t && t->b == aus.b && t->h == aus.h) for (size_t i = 0; i < aus.p.size(); ++i) if (t->p[i] >> 24) {
        size_t best = 0; int weit = 1 << 30;
        for (size_t j = 0; j < std::min(grau->p.size(), farbe->p.size()); ++j) if (const int d = std::abs(static_cast<int>(grau->p[j] & 255) - static_cast<int>(t->p[i] & 255)); d < weit) { weit = d; best = j; }
        aus.p[i] = 0xFF000000u | farbe->p[best];
    }
    return true;
}
struct V { float x, y, z; };
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
struct Flaeche { V o, u, v; float tu, tv, tb, th; int seite; };  // Ecke, zwei Kanten, Ausschnitt im Bild
struct Maler {
    std::uint32_t* aus; int zeile; float cd, sd, cn, sn, mal;
    std::vector<float> tiefe = std::vector<float>(static_cast<size_t>(kB) * kH, -1e9f);
    V dreh(V p) const { const float x = cd * p.x + sd * p.z, z = cd * p.z - sd * p.x; return {x, cn * p.y - sn * z, sn * p.y + cn * z}; }  // z zum Betrachter
    void male(const Flaeche& f, const Bild* b, std::uint32_t farbe) {
        static constexpr V n[6]{{0, 0, 1}, {0, 0, -1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
        const V o = dreh({f.o.x, f.o.y - 16, f.o.z}), u = dreh(f.u), v = dreh(f.v), no = dreh(n[f.seite]);
        const float hell = .62f + .38f * std::abs(no.x * -.3f + no.y * .55f + no.z * .78f);
        const float ox = kB / 2.f + o.x * mal, oy = kH / 2.f - o.y * mal, ux = u.x * mal, uy = -u.y * mal, vx = v.x * mal, vy = -v.y * mal, det = ux * vy - uy * vx;
        if (std::abs(det) < 1e-3f) return;
        const int x0 = std::max(0, static_cast<int>(std::floor(ox + std::min({0.f, ux, vx, ux + vx})))), x1 = std::min(kB - 1, static_cast<int>(std::ceil(ox + std::max({0.f, ux, vx, ux + vx}))));
        const int y0 = std::max(0, static_cast<int>(std::floor(oy + std::min({0.f, uy, vy, uy + vy})))), y1 = std::min(kH - 1, static_cast<int>(std::ceil(oy + std::max({0.f, uy, vy, uy + vy}))));
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const float dx = static_cast<float>(x) + .5f - ox, dy = static_cast<float>(y) + .5f - oy, s = (dx * vy - dy * vx) / det, t = (dy * ux - dx * uy) / det;
            if (s < 0 || t < 0 || s >= 1 || t >= 1) continue;
            const float z = o.z + s * u.z + t * v.z;
            const size_t i = static_cast<size_t>(y) * kB + static_cast<size_t>(x);
            if (z <= tiefe[i]) continue;
            std::uint32_t c = farbe;
            if (b) {
                const int px = std::clamp(static_cast<int>(f.tu + s * f.tb), 0, b->b - 1), py = std::clamp(static_cast<int>(f.tv + t * f.th), 0, b->h - 1);
                c = b->p[static_cast<size_t>(py) * static_cast<size_t>(b->b) + static_cast<size_t>(px)];
                if (c >> 24 < 26) continue;
            }
            tiefe[i] = z;
            auto ton = [&](int sh) { return static_cast<std::uint32_t>(static_cast<float>(c >> sh & 255) * hell) << sh; };
            aus[static_cast<size_t>(y) * static_cast<size_t>(zeile) + static_cast<size_t>(x)] = 0xFF000000u | ton(0) | ton(8) | ton(16);
        }
    }
    // Kasten wie in Minecrafts Modellen: w x h x d, Bild ab (tu, tv), ringsum um „dick“ größer. spiegel = linker Arm, linkes Bein
    void kasten(V ab, float w, float h, float d, float dick, const Bild* b, float tu, float tv, bool spiegel, std::uint32_t farbe = 0) {
        const float x0 = ab.x - dick, x1 = ab.x + w + dick, y0 = ab.y - dick, y1 = ab.y + h + dick, z0 = ab.z - dick, z1 = ab.z + d + dick, W = x1 - x0, H = y1 - y0, D = z1 - z0;
        // Seiten: vorn, hinten, rechts (links im Bild), links, oben, unten
        Flaeche f[6]{{{x0, y1, z1}, {W, 0, 0}, {0, -H, 0}, tu + d, tv + d, w, h, 0}, {{x1, y1, z0}, {-W, 0, 0}, {0, -H, 0}, tu + 2 * d + w, tv + d, w, h, 1},
                     {{x0, y1, z0}, {0, 0, D}, {0, -H, 0}, tu, tv + d, d, h, 2}, {{x1, y1, z1}, {0, 0, -D}, {0, -H, 0}, tu + d + w, tv + d, d, h, 3},
                     {{x0, y1, z0}, {W, 0, 0}, {0, 0, D}, tu + d, tv, w, d, 4}, {{x0, y0, z0}, {W, 0, 0}, {0, 0, D}, tu + d + w, tv, w, d, 5}};
        if (spiegel) {
            std::swap(f[2].tu, f[3].tu);
            for (auto& q : f) { q.tu += q.tb; q.tb = -q.tb; q.tu -= 1e-3f; }
        }
        for (auto& q : f) male(q, b, farbe);
    }
};
}  // namespace

bool malen(const Stueck (&s)[4], float drehung, float neigung, std::uint32_t* aus, int zeile) {
    Bild bild[4];
    bool da = true;
    for (int i = 0; i < 4; ++i) if (s[i].material) da &= zusammen(s[i], i == 2, bild[i]);
    if (!da) return false;
    for (int y = 0; y < kH; ++y) std::fill_n(aus + static_cast<size_t>(y) * static_cast<size_t>(zeile), kB, 0u);
    Maler m{aus, zeile, std::cos(drehung), std::sin(drehung), std::cos(neigung), std::sin(neigung), 11.5f};
    constexpr std::uint32_t haut = 0xFF8A8F94;  // die Figur darunter, einfarbig
    m.kasten({-4, 24, -4}, 8, 8, 8, 0, nullptr, 0, 0, false, haut);
    m.kasten({-4, 12, -2}, 8, 12, 4, 0, nullptr, 0, 0, false, haut);
    for (float x : {-8.f, 4.f}) m.kasten({x, 12, -2}, 4, 12, 4, 0, nullptr, 0, 0, false, haut);
    for (float x : {-4.f, 0.f}) m.kasten({x, 0, -2}, 4, 12, 4, 0, nullptr, 0, 0, false, haut);
    if (s[0].material) m.kasten({-4, 24, -4}, 8, 8, 8, 1, &bild[0], 0, 0, false);
    if (s[1].material) {
        m.kasten({-4, 12, -2}, 8, 12, 4, 1, &bild[1], 16, 16, false);
        m.kasten({-8, 12, -2}, 4, 12, 4, .99f, &bild[1], 40, 16, false);
        m.kasten({4, 12, -2}, 4, 12, 4, .99f, &bild[1], 40, 16, true);
    }
    if (s[2].material) {
        m.kasten({-4, 12, -2}, 8, 12, 4, .5f, &bild[2], 16, 16, false);
        m.kasten({-4, 0, -2}, 4, 12, 4, .5f, &bild[2], 0, 16, false);
        m.kasten({0, 0, -2}, 4, 12, 4, .49f, &bild[2], 0, 16, true);
    }
    if (s[3].material) {
        m.kasten({-4, 0, -2}, 4, 12, 4, 1, &bild[3], 0, 16, false);
        m.kasten({0, 0, -2}, 4, 12, 4, .99f, &bild[3], 0, 16, true);
    }
    return true;
}
}  // namespace trims
