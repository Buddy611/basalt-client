#include "leinwand.h"
#include <algorithm>
#include <cmath>
#include <iterator>

using design::Farbe;

namespace {
unsigned naechstes(const std::string& s, size_t& i) {  // UTF-8
    unsigned c = static_cast<unsigned char>(s[i++]);
    int n = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (n) c &= 0x3F >> n;
    while (n-- && i < s.size()) c = c << 6 | (static_cast<unsigned char>(s[i++]) & 0x3F);
    return c;
}
const atlas::Zeichen* zeichen(unsigned c, bool titel) {
    auto suche = [c](const atlas::Zeichen* a, const atlas::Zeichen* e) {
        auto p = std::lower_bound(a, e, static_cast<int>(c), [](const atlas::Zeichen& z, int v) { return z.code < v; });
        return p != e && p->code == static_cast<int>(c) ? p : nullptr;
    };
    return titel ? suche(std::begin(atlas::kTitel), std::end(atlas::kTitel)) : suche(std::begin(atlas::kText), std::end(atlas::kText));
}
}  // namespace

void Leinwand::dazu(Rechteck r, const float uv[4], Farbe f, Farbe rand, float ecken, float breite, float art, float weich) {
    Stueck s{{r.x * faktor + ox, r.y * faktor + oy, r.b * faktor, r.h * faktor}, {uv[0], uv[1], uv[2], uv[3]}, {f.r, f.g, f.b, f.a * deck},
             {rand.r, rand.g, rand.b, rand.a * deck}, {schnitt.x, schnitt.y, schnitt.x + schnitt.b, schnitt.y + schnitt.h}, {ecken * faktor, breite * faktor, art, weich}};
    if (art != 5 && std::floor(faktor) == faktor) for (float& v : s.ort) v = std::round(v);  // keine halben Pixel
    stuecke.push_back(s);
}
void Leinwand::flaeche(Rechteck r, Farbe f, Farbe rand, float breite, float ecken) { const float uv[4]{}; dazu(r, uv, f, rand, ecken, breite, 0, 0); }
void Leinwand::platte(Rechteck r, Farbe f, bool ueber, bool tief, float ecken) {
    using namespace design;
    flaeche(r, f, ueber ? kWeiss : kPlatteRand, kRahmen, ecken);
    if (ecken > 0) return;  // runde Ecken: ohne Kanten
    const float x = r.x + kRahmen, y = r.y + kRahmen, b = r.b - 2 * kRahmen, h = r.h - 2 * kRahmen, u = tief ? 2.f : 4.f;
    flaeche({x, y, b, 2}, tief ? kTiefDunkel : kLicht);
    flaeche({x, y + 2, 2, h - 2 - u}, tief ? kTiefDunkel : kLicht);
    flaeche({x, y + h - u, b, u}, tief ? kTiefHell : kKante);
}
void Leinwand::hinten(float alpha) {
    const float uv[4]{}; const float f = faktor, x = ox, y = oy;
    faktor = 1; ox = oy = 0; dazu({0, 0, bildB, bildH}, uv, {1, 1, 1, alpha}, {}, 0, 0, 2, 0); faktor = f; ox = x; oy = y;
}
void Leinwand::bild(const atlas::Bild& b, float x, float y, float mal, Farbe f) {
    constexpr float g = atlas::kGroesse;
    const float uv[4]{b.x / g, b.y / g, (b.x + b.b) / g, (b.y + b.h) / g};
    const float ganz = mal * faktor;
    dazu({x, y, b.b * mal, b.h * mal}, uv, f, {}, 0, 0, 1, std::floor(ganz) == ganz ? 0.f : 1.f);
}
void Leinwand::kartenbild(Rechteck r, float u, float v, float halb, float drehung, Farbe leer, Farbe rand, float breite, float ecken) {
    const float uv[4]{u - halb, v - halb, u + halb, v + halb};
    dazu(r, uv, leer, rand, ecken, breite, 3, drehung);
}
void Leinwand::kachel(Rechteck r, int platz, Rechteck teil, Farbe f) {  // Itembilder liegen neben der Minimap im selben Bild
    const float x = 256 + static_cast<float>(platz % 8) * 32 + teil.x, y = static_cast<float>(platz / 8) * 32 + teil.y, uv[4]{x / 1024, y / 896, (x + teil.b) / 1024, (y + teil.h) / 896};
    dazu(r, uv, f, {}, 0, 0, 6, 0);
}
void Leinwand::grossbild(Rechteck r, Rechteck teil, Farbe leer) {
    const float uv[4]{teil.x / 1024, teil.y / 640, (teil.x + teil.b) / 1024, (teil.y + teil.h) / 640};
    dazu(r, uv, leer, {}, 0, 0, 7, 0);
}
void Leinwand::farbrad(Rechteck r, float hell, Farbe rand, float breite) { const float uv[4]{}; dazu(r, uv, design::kWeiss, rand, 0, breite, 8, hell); }
void Leinwand::durchsichtig(Rechteck r, Farbe f) {
    const float uv[4]{}; dazu(r, uv, f, {}, 0, 0, 9, 0);
    const float (&o)[4] = stuecke.back().ort;
    const float x = std::floor(o[0]), y = std::floor(o[1]), re = std::ceil(o[0] + o[2]), un = std::ceil(o[1] + o[3]);
    if (darunter.b <= 0) { darunter = {x, y, re - x, un - y}; return; }
    const float nx = std::min(x, darunter.x), ny = std::min(y, darunter.y);
    darunter = {nx, ny, std::max(re, darunter.x + darunter.b) - nx, std::max(un, darunter.y + darunter.h) - ny};
}
void Leinwand::linie(float x0, float y0, float x1, float y1, float dick, Farbe f, bool kappe) {
    const float uv[4]{}, b = std::hypot(x1 - x0, y1 - y0) + (kappe ? dick : 1 / faktor) + 2 / faktor, h = dick + 2 / faktor;
    dazu({(x0 + x1 - b) / 2, (y0 + y1 - h) / 2, b, h}, uv, f, {}, 0, 0, 5, std::atan2(y1 - y0, x1 - x0));
}
void Leinwand::pfeil(Rechteck r, float drehung, Farbe f, Farbe rand) { const float uv[4]{}; dazu(r, uv, f, rand, 0, 1.5f, 4, drehung); }
void Leinwand::symbol(const atlas::Bild& b, float x, float y, float mal, Farbe f) {
    Farbe s = design::kSchatten; s.a *= f.a;
    bild(b, x + 2, y + 3, mal, s); bild(b, x, y, mal, f);
}
float Leinwand::breite(const std::string& s, bool titel, float mal) const {
    float w = 0;
    for (size_t i = 0; i < s.size();) if (auto* z = zeichen(naechstes(s, i), titel)) w += z->weite * mal;
    return w;
}
void Leinwand::text(const std::string& s, float x, float y, bool titel, float mal, Farbe f, bool schatten) {
    for (int d = schatten ? 0 : 1; d < 2; ++d) {
        float px = x;
        Farbe c = f; if (d == 0) { c = design::kSchatten; c.a *= f.a; }
        const float v = d == 0 ? mal : 0;
        for (size_t i = 0; i < s.size();) {
            auto* z = zeichen(naechstes(s, i), titel);
            if (!z) continue;
            if (z->b) bild({z->x, z->y, z->b, z->h}, px + z->dx * mal + v, y + z->dy * mal + v, mal, c);
            px += z->weite * mal;
        }
    }
}

void mitte(Leinwand& l, const std::string& s, Rechteck r, bool titel, float mal, Farbe f, bool schatten) {
    l.text(s, std::round(r.x + (r.b - l.breite(s, titel, mal)) / 2), std::round(r.y + r.h / 2 + 3.5f * mal), titel, mal, f, schatten);
}
std::string einzeile(const Leinwand& l, const std::string& s, float breit, float stufe) {
    if (l.breite(s, false, stufe) <= breit) return s;
    std::string t = s;
    while (!t.empty() && l.breite(t + "…", false, stufe) > breit) { while (t.size() > 1 && (static_cast<unsigned char>(t.back()) & 0xC0) == 0x80) t.pop_back(); t.pop_back(); }
    while (!t.empty() && t.back() == ' ') t.pop_back();
    return t + "…";
}
std::vector<std::string> umbruch(const Leinwand& l, const std::string& s, float breit, size_t zeilen) {
    std::vector<std::string> z{""};
    for (size_t i = 0; i < s.size();) {
        size_t e = s.find(' ', i);
        if (e == std::string::npos) e = s.size();
        const std::string wort = s.substr(i, e - i), neu = z.back().empty() ? wort : z.back() + " " + wort;
        if (l.breite(neu, false, 2) <= breit || z.back().empty()) z.back() = neu;
        else if (z.size() < zeilen) z.push_back(wort);
        else { z.back() += "…"; break; }
        i = e + 1;
    }
    return z;
}
void absatz(Leinwand& l, const std::string& s, float x, float y, float breit, size_t zeilen, Farbe f) {
    for (auto& z : umbruch(l, s, breit, zeilen)) { l.text(z, x, y, false, 2, f); y += 18; }
}
void kreuz(Leinwand& l, Rechteck k, Farbe f) {
    const float x = k.x + k.b / 2 - 7, y = k.y + k.h / 2 - 7;
    for (int i = 0; i < 7; ++i) for (int j : {i, 6 - i}) l.flaeche({x + 2 * i, y + 2 * j, 2, 2}, f);
}
