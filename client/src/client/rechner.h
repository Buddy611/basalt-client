// Rechnet eine getippte Rechnung aus, für das Modul „Calculator“. Keine Abhängigkeiten, geprüft in test/tests.cpp
#pragma once
#include <cmath>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <string_view>

namespace rechner {
constexpr double kStack = 64, kShulker = 27 * 64;

class Leser {
public:
    Leser(std::string_view s, bool grad) : s_(s), grad_(grad) {}
    double alles() {
        const double w = summe();
        if (leer(), i_ < s_.size()) throw std::runtime_error("Check your input");
        if (!std::isfinite(w)) throw std::runtime_error("Too large");
        return std::abs(w) < 1e-14 ? 0 : w;  // sin(180) ist sonst nicht ganz 0
    }
private:
    std::string_view s_;
    bool grad_;
    size_t i_ = 0;
    int tief_ = 0;
    void leer() { while (i_ < s_.size() && s_[i_] == ' ') ++i_; }
    bool nimm(std::string_view w) { leer(); if (s_.substr(i_, w.size()) != w) return false; i_ += w.size(); return true; }
    double summe() {
        if (++tief_ > 60) throw std::runtime_error("Too many brackets");
        double w = produkt();
        for (;;) if (nimm("+")) w += produkt(); else if (nimm("-")) w -= produkt(); else break;
        --tief_;
        return w;
    }
    static double teiler(double w) { if (w == 0) throw std::runtime_error("Cannot divide by zero"); return w; }
    double produkt() {
        double w = vorzeichen();
        for (;;) {
            if (nimm("*")) w *= vorzeichen();
            else if (nimm("/")) w /= teiler(vorzeichen());
            else if (nimm("mod")) { const double t = teiler(vorzeichen()); w -= t * std::floor(w / t); }
            else if (leer(), i_ < s_.size() && std::string_view("+-).,0123456789").find(s_[i_]) == std::string_view::npos) w *= hoch();  // 2(3) und 2pi
            else return w;
        }
    }
    double vorzeichen() {
        bool minus = false;
        for (;;) if (nimm("-")) minus = !minus; else if (!nimm("+")) break;
        const double w = hoch();
        return minus ? -w : w;
    }
    double hoch() {
        const double w = danach();
        if (!nimm("^")) return w;
        if (++tief_ > 60) throw std::runtime_error("Too many brackets");
        const double r = std::pow(w, vorzeichen());
        --tief_;
        if (std::isnan(r)) throw std::runtime_error("Not possible");
        return r;
    }
    double danach() {  // Zeichen hinter der Zahl: 5! 20% 3s
        double w = zahl();
        for (;;) {
            leer();
            const std::string_view rest = s_.substr(i_);
            if (nimm("!")) {
                if (w < 0 || w > 170 || w != std::floor(w)) throw std::runtime_error("Only whole numbers up to 170");
                double f = 1; for (int k = 2; k <= static_cast<int>(w); ++k) f *= k;
                w = f;
            } else if (nimm("%")) w /= 100;
            else if (!rest.starts_with("sin") && !rest.starts_with("sqrt") && nimm("s")) w *= kStack;
            else return w;
        }
    }
    double zahl() {
        leer();
        if (i_ >= s_.size()) throw std::runtime_error("");  // noch nicht fertig getippt
        if (nimm("(")) { const double w = summe(); if (!nimm(")") && i_ < s_.size()) throw std::runtime_error("Check your input"); return w; }  // fehlt die Klammer am Ende, ist das egal
        constexpr double kPi = 3.14159265358979323846;
        for (const std::string_view f : {"sin", "cos", "tan", "sqrt", "log", "ln", "abs"}) if (nimm(f)) {
            if (++tief_ > 60) throw std::runtime_error("Too many brackets");
            const double w = danach(), b = grad_ ? w * kPi / 180 : w;
            --tief_;
            if (f == "sin") return std::sin(b);
            if (f == "cos") return std::cos(b);
            if (f == "tan") { if (std::abs(std::cos(b)) < 1e-12) throw std::runtime_error("Not possible"); return std::tan(b); }
            if (f == "abs") return std::abs(w);
            if (f == "sqrt" ? w < 0 : w <= 0) throw std::runtime_error("Not possible");
            return f == "sqrt" ? std::sqrt(w) : f == "log" ? std::log10(w) : std::log(w);
        }
        if (nimm("pi")) return kPi;
        if (nimm("e")) return std::exp(1.0);
        double w = 0, stelle = 1; bool da = false, komma = false;
        for (; i_ < s_.size(); ++i_) {
            const char c = s_[i_];
            if (c >= '0' && c <= '9') { da = true; if (komma) w += (c - '0') * (stelle /= 10); else w = w * 10 + (c - '0'); }
            else if ((c == '.' || c == ',') && !komma) komma = true;
            else break;
        }
        if (!da) throw std::runtime_error("Check your input");
        if (i_ < s_.size() && s_[i_] == 'E') {  // so schreiben wir sehr große und kleine Ergebnisse
            int p = 0, n = 0;
            if (std::sscanf(std::string(s_.substr(i_ + 1, 5)).c_str(), "%d%n", &p, &n) != 1) throw std::runtime_error("Check your input");
            i_ += 1 + static_cast<size_t>(n); w *= std::pow(10, p);
        }
        return w;
    }
};
inline double rechne(std::string_view s, bool grad) { return Leser(s, grad).alles(); }  // wirft mit Text für den Spieler, leer = noch nicht fertig
inline std::string schreibe(double w) {
    char t[40];
    const double a = std::abs(w);
    std::snprintf(t, sizeof t, a && (a >= 1e15 || a < 1e-6) ? "%.10G" : a >= 1e10 ? "%.15g" : "%.10g", w);
    return t;
}
// 200 = "3 stacks + 8", ab einer vollen Kiste dazu, wie viele Shulkerkisten das sind. Leer unter einem Stack und bei Kommazahlen
inline std::string stacks(double w) {
    if (w < kStack || w > 1e9 || w != std::floor(w)) return "";
    const auto n = static_cast<long long>(w);
    std::string t = std::to_string(n / 64) + (n / 64 == 1 ? " stack" : " stacks") + (n % 64 ? " + " + std::to_string(n % 64) : "");
    if (w >= kShulker) { char k[40]; std::snprintf(k, sizeof k, "%.10g", std::round(w / kShulker * 100) / 100); t += std::string(", ") + k + (w == kShulker ? " shulker box" : " shulker boxes"); }
    return t;
}
}  // namespace rechner
