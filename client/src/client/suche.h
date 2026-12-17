// Suche nach Mustern im geladenen Programm und Lesen aus seinem Speicher. Gemeinsam für spiel.cpp und welt.cpp.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace suche {

using Byte = unsigned char;
struct Bereich { const Byte *von, *bis; };

inline std::vector<int> muster(const char* s) {
    std::vector<int> m;
    for (; *s; ++s) {
        if (*s == ' ') continue;
        m.push_back(*s == '?' ? -1 : static_cast<int>(std::strtol(std::string(s, 2).c_str(), nullptr, 16)));
        ++s;
    }
    return m;
}
// Springt mit memchr von einem seltenen Byte des Musters zum nächsten: häufige Bytes wie 48 8B stehen überall und machen die Suche zäh
inline std::vector<const Byte*> treffer(Bereich b, const std::vector<int>& m, size_t hoechstens = 2) {
    std::vector<const Byte*> r;
    const size_t n = m.size();
    auto wert = [](int v) {
        if (v < 0) return 99;
        static constexpr Byte kHaeufig[]{0x00, 0x48, 0xFF, 0x8B, 0x0F, 0x89, 0x24, 0x8D, 0x4C, 0xE8, 0x01, 0xC0, 0x85, 0x20, 0x44, 0x41, 0x49, 0x08, 0x74, 0x4D, 0x54, 0x84, 0x15, 0x5C, 0x40, 0x10, 0x83, 0x05, 0xC1, 0x75, 0xCC, 0x45, 0x28, 0x02, 0x50, 0x30, 0x18, 0xC7, 0x03, 0x4E};
        for (int i = 0; i < static_cast<int>(sizeof kHaeufig); ++i) if (kHaeufig[i] == v) return 50 - i;
        return 0;
    };
    size_t anker = 0;
    for (size_t i = 1; i < n; ++i) if (wert(m[i]) < wert(m[anker])) anker = i;
    for (const Byte* p = b.von; p + n <= b.bis;) {
        p = static_cast<const Byte*>(std::memchr(p + anker, m[anker], static_cast<size_t>(b.bis - p) - n + 1));
        if (!p) break;
        p -= anker;
        size_t i = 0;
        while (i < n && (m[i] < 0 || p[i] == m[i])) ++i;
        if (i == n) { r.push_back(p); if (r.size() >= hoechstens) break; }
        ++p;
    }
    return r;
}
inline const IMAGE_NT_HEADERS64* kopf(const Byte* basis) { return reinterpret_cast<const IMAGE_NT_HEADERS64*>(basis + reinterpret_cast<const IMAGE_DOS_HEADER*>(basis)->e_lfanew); }

// Anfang der Funktion aus der Ausnahme-Tabelle des Programms
inline const Byte* anfang(const Byte* basis, const Byte* stelle) {
    const auto& d = kopf(basis)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    auto* von = reinterpret_cast<const RUNTIME_FUNCTION*>(basis + d.VirtualAddress);
    auto* bis = von + d.Size / sizeof(RUNTIME_FUNCTION);
    const auto rva = static_cast<DWORD>(stelle - basis);
    auto* f = std::upper_bound(von, bis, rva, [](DWORD r, const RUNTIME_FUNCTION& x) { return r < x.BeginAddress; });
    if (f == von || rva >= (--f)->EndAddress) return nullptr;
    return basis + f->BeginAddress;
}
// Alle Treffer im Programmcode
inline std::vector<const Byte*> imCode(const Byte* basis, const char* sig, size_t hoechstens) {
    std::vector<const Byte*> t;
    const auto m = muster(sig);
    const auto* nt = kopf(basis);
    const auto* s = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++s)
        if (s->Characteristics & IMAGE_SCN_MEM_EXECUTE) { auto n = treffer({basis + s->VirtualAddress, basis + s->VirtualAddress + s->Misc.VirtualSize}, m, hoechstens); t.insert(t.end(), n.begin(), n.end()); }
    return t;
}
inline int zahl(const Byte* p) { int z; std::memcpy(&z, p, sizeof z); return z; }
inline void* sprung(const Byte* p) { return const_cast<Byte*>(p + 4 + zahl(p)); }  // Ziel einer Sprungweite

// Lesen im laufenden Spiel, nur innerhalb von __try benutzen
template <class T> inline T lesen(const void* p, int abstand) { return *reinterpret_cast<const T*>(static_cast<const Byte*>(p) + abstand); }
// nocf: manche Funktionen stehen nicht in der Sprungliste des Spiels
__declspec(guard(nocf)) inline void* ruf(void* p, int platz) { return lesen<void*(__fastcall*)(void*)>(lesen<void*>(p, 0), platz)(p); }

// Kennung wie „minecraft:plains“: Prüfzahl, dann entweder ein Text (Kennzahl 0) oder ein Zeiger auf einen festen Text (1)
template <size_t N> inline void kennung(const void* wo, char (&aus)[N]) {
    const Byte* n = static_cast<const Byte*>(wo) + 8;
    const char* t = n[32] == 1 || lesen<size_t>(n, 24) > 15 ? lesen<const char*>(n, 0) : reinterpret_cast<const char*>(n);
    for (size_t i = 0; i < N; ++i) aus[i] = 0;
    if (!t) return;
    for (size_t i = 0; i < N - 1; ++i) {
        const char c = t[i];
        if (!c) return;
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == ':' || c == '.')) { aus[0] = 0; return; }
        aus[i] = c;
    }
}

}  // namespace suche
