// Kleiner eigener JSON-Leser/-Schreiber (nur was der Client braucht, keine Fremdbibliothek).
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace json {

struct Wert {
    enum Art { Null, Bool, Zahl, Text, Liste, Objekt } art = Null;
    bool b = false;
    double z = 0;
    std::string t;
    std::vector<Wert> liste;
    std::map<std::string, Wert> objekt;

    Wert() = default;
    Wert(bool v) : art(Bool), b(v) {}
    Wert(int v) : art(Zahl), z(v) {}
    Wert(double v) : art(Zahl), z(v) {}
    Wert(const char* v) : art(Text), t(v) {}
    Wert(std::string v) : art(Text), t(std::move(v)) {}
    static Wert neuesObjekt() { Wert w; w.art = Objekt; return w; }

    Wert& operator[](const std::string& k) {
        if (art != Objekt) { *this = neuesObjekt(); }
        return objekt[k];
    }
    const Wert* finde(const std::string& k) const {
        if (art != Objekt) return nullptr;
        auto it = objekt.find(k);
        return it == objekt.end() ? nullptr : &it->second;
    }
    std::string text(const std::string& k, const std::string& sonst = "") const {
        auto* w = finde(k); return w && w->art == Text ? w->t : sonst;
    }
    int zahl(const std::string& k, int sonst = 0) const {
        auto* w = finde(k);
        return w && w->art == Zahl && std::fabs(w->z) < 2e9 ? static_cast<int>(w->z) : sonst;
    }
    bool wahr(const std::string& k, bool sonst = false) const {
        auto* w = finde(k); return w && w->art == Bool ? w->b : sonst;
    }
};

class Leser {
public:
    explicit Leser(const std::string& s) : s_(s) {}
    bool lies(Wert& aus) {
        if (s_.compare(0, 3, "\xEF\xBB\xBF") == 0) p_ = 3;  // BOM (Windows-Editor)
        if (!wert(aus, 0)) return false;
        leer();
        return p_ == s_.size();
    }

private:
    const std::string& s_;
    size_t p_ = 0;

    void leer() { while (p_ < s_.size() && (s_[p_] == ' ' || s_[p_] == '\t' || s_[p_] == '\n' || s_[p_] == '\r')) ++p_; }
    bool nimm(char c) { leer(); if (p_ < s_.size() && s_[p_] == c) { ++p_; return true; } return false; }
    bool wort(const char* w) {
        size_t n = std::char_traits<char>::length(w);
        if (s_.compare(p_, n, w) != 0) return false;
        p_ += n; return true;
    }
    static void utf8(std::string& aus, unsigned c) {
        if (c < 0x80) aus += static_cast<char>(c);
        else if (c < 0x800) { aus += static_cast<char>(0xC0 | c >> 6); aus += static_cast<char>(0x80 | (c & 63)); }
        else if (c < 0x10000) {
            aus += static_cast<char>(0xE0 | c >> 12); aus += static_cast<char>(0x80 | (c >> 6 & 63)); aus += static_cast<char>(0x80 | (c & 63));
        } else {
            aus += static_cast<char>(0xF0 | c >> 18); aus += static_cast<char>(0x80 | (c >> 12 & 63));
            aus += static_cast<char>(0x80 | (c >> 6 & 63)); aus += static_cast<char>(0x80 | (c & 63));
        }
    }
    bool hex4(unsigned& c) {
        if (p_ + 4 > s_.size()) return false;
        c = 0;
        for (int i = 0; i < 4; ++i) {
            char h = s_[p_++]; c <<= 4;
            if (h >= '0' && h <= '9') c |= h - '0';
            else if (h >= 'a' && h <= 'f') c |= h - 'a' + 10;
            else if (h >= 'A' && h <= 'F') c |= h - 'A' + 10;
            else return false;
        }
        return true;
    }
    bool text(std::string& aus) {
        if (!nimm('"')) return false;
        while (p_ < s_.size()) {
            char c = s_[p_++];
            if (c == '"') return true;
            if (static_cast<unsigned char>(c) < 0x20) return false;
            if (c != '\\') { aus += c; continue; }
            if (p_ >= s_.size()) return false;
            switch (s_[p_++]) {
                case '"': aus += '"'; break;
                case '\\': aus += '\\'; break;
                case '/': aus += '/'; break;
                case 'b': aus += '\b'; break;
                case 'f': aus += '\f'; break;
                case 'n': aus += '\n'; break;
                case 'r': aus += '\r'; break;
                case 't': aus += '\t'; break;
                case 'u': {
                    unsigned a, b;
                    if (!hex4(a)) return false;
                    if (a >= 0xD800 && a < 0xDC00) {
                        if (!wort("\\u") || !hex4(b) || b < 0xDC00 || b > 0xDFFF) return false;
                        a = 0x10000 + ((a - 0xD800) << 10) + (b - 0xDC00);
                    }
                    utf8(aus, a);
                    break;
                }
                default: return false;
            }
        }
        return false;
    }
    bool wert(Wert& aus, int tiefe) {
        if (tiefe > 32) return false;
        leer();
        if (p_ >= s_.size()) return false;
        char c = s_[p_];
        if (c == '{') {
            ++p_; aus = Wert::neuesObjekt();
            if (nimm('}')) return true;
            do {
                std::string k; Wert v;
                if (!text(k) || !nimm(':') || !wert(v, tiefe + 1)) return false;
                aus.objekt[k] = std::move(v);
            } while (nimm(','));
            return nimm('}');
        }
        if (c == '[') {
            ++p_; aus = Wert(); aus.art = Wert::Liste;
            if (nimm(']')) return true;
            do { Wert v; if (!wert(v, tiefe + 1)) return false; aus.liste.push_back(std::move(v)); } while (nimm(','));
            return nimm(']');
        }
        if (c == '"') { aus = Wert(std::string()); return text(aus.t); }
        if (wort("true")) { aus = Wert(true); return true; }
        if (wort("false")) { aus = Wert(false); return true; }
        if (wort("null")) { aus = Wert(); return true; }
        if (c != '-' && (c < '0' || c > '9')) return false;
        char* ende = nullptr;
        aus = Wert(std::strtod(s_.c_str() + p_, &ende));
        p_ = ende - s_.c_str();
        return true;
    }
};

inline bool lesen(const std::string& s, Wert& aus) { return Leser(s).lies(aus); }

inline void textSchreiben(const std::string& t, std::string& aus) {
    aus += '"';
    for (char c : t) {
        if (c == '"' || c == '\\') { aus += '\\'; aus += c; }
        else if (c == '\n') aus += "\\n";
        else if (static_cast<unsigned char>(c) < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); aus += b; }
        else aus += c;
    }
    aus += '"';
}

inline void schreiben(const Wert& w, std::string& aus, int tiefe = 0) {
    const std::string ein(static_cast<size_t>(tiefe + 1) * 2, ' '), zu(static_cast<size_t>(tiefe) * 2, ' ');
    switch (w.art) {
        case Wert::Null: aus += "null"; break;
        case Wert::Bool: aus += w.b ? "true" : "false"; break;
        case Wert::Zahl: { char b[40]; std::snprintf(b, sizeof b, "%.15g", w.z); aus += b; break; }
        case Wert::Text: textSchreiben(w.t, aus); break;
        case Wert::Liste: {
            if (w.liste.empty()) { aus += "[]"; break; }
            aus += "[\n"; bool erst = true;
            for (auto& v : w.liste) { if (!erst) aus += ",\n"; erst = false; aus += ein; schreiben(v, aus, tiefe + 1); }
            aus += "\n" + zu + "]"; break;
        }
        case Wert::Objekt: {
            if (w.objekt.empty()) { aus += "{}"; break; }
            aus += "{\n"; bool erst = true;
            for (auto& [k, v] : w.objekt) {
                if (!erst) aus += ",\n"; erst = false;
                aus += ein; textSchreiben(k, aus); aus += ": "; schreiben(v, aus, tiefe + 1);
            }
            aus += "\n" + zu + "}"; break;
        }
    }
}

}  // namespace json
