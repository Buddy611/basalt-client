#include "oreui.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include "../gemeinsam/dateien.h"
#include "erzeugt/themen.h"
#include "oreui_anhang.h"

namespace oreui {
namespace {

constexpr wchar_t kEnde[] = L"\\gui\\dist\\hbui\\index.html";
std::wstring g_kopieW;
std::string g_kopieA;  // leer, wenn der Pfad nicht in die Windows-Zeichentabelle passt
int g_gefunden = 0;

enum Weg { DateiW, DateiA, Datei2, MerkmaleW, MerkmaleExW, SucheW, SucheExW, OeffneW, OeffneWs, OeffneWf, OeffneA, OeffneAs, kWege };
constexpr const char* kName[kWege]{"CreateFileW", "CreateFileA", "CreateFile2", "GetFileAttributesW", "GetFileAttributesExW", "FindFirstFileW", "FindFirstFileExW", "_wfopen", "_wfopen_s", "_wfsopen", "fopen", "fopen_s"};
void* g_original[kWege]{};
std::atomic<int> g_benutzt[kWege]{};

// Endet der Pfad auf …\gui\dist\hbui\index.html? Läuft bei jedem Dateizugriff, deshalb erst das letzte Zeichen.
template <class Z>
bool gemeint(const Z* p) {
    if (!p) return false;
    size_t n = 0;
    while (p[n]) ++n;
    constexpr size_t k = std::size(kEnde) - 1;
    if (n < k || (p[n - 1] | 32) != 'l') return false;
    for (size_t i = 0; i < k; ++i) {
        wchar_t z = static_cast<wchar_t>(static_cast<std::make_unsigned_t<Z>>(p[n - k + i]));
        if (z == L'/') z = L'\\';
        if (z >= L'A' && z <= L'Z') z += 32;
        if (z != kEnde[i]) return false;
    }
    return true;
}
const wchar_t* pfad(const wchar_t* p, Weg w) {
    if (!gemeint(p)) return p;
    ++g_benutzt[w];
    return g_kopieW.c_str();
}
const char* pfad(const char* p, Weg w) {
    if (g_kopieA.empty() || !gemeint(p)) return p;
    ++g_benutzt[w];
    return g_kopieA.c_str();
}
template <class F> F echt(Weg w) { return reinterpret_cast<F>(g_original[w]); }
bool nurLesen(DWORD zugriff, DWORD art) { return !(zugriff & (GENERIC_WRITE | GENERIC_ALL | DELETE | FILE_WRITE_DATA | FILE_APPEND_DATA)) && art == OPEN_EXISTING; }
template <class Z> bool nurLesen(const Z* art) { return art && art[0] == 'r' && art[1] != '+' && !(art[1] && art[2] == '+'); }

HANDLE WINAPI meinDateiW(LPCWSTR p, DWORD z, DWORD t, LPSECURITY_ATTRIBUTES s, DWORD a, DWORD m, HANDLE v) {
    return echt<decltype(&CreateFileW)>(DateiW)(nurLesen(z, a) ? pfad(p, DateiW) : p, z, t, s, a, m, v);
}
HANDLE WINAPI meinDateiA(LPCSTR p, DWORD z, DWORD t, LPSECURITY_ATTRIBUTES s, DWORD a, DWORD m, HANDLE v) {
    return echt<decltype(&CreateFileA)>(DateiA)(nurLesen(z, a) ? pfad(p, DateiA) : p, z, t, s, a, m, v);
}
HANDLE WINAPI meinDatei2(LPCWSTR p, DWORD z, DWORD t, DWORD a, LPCREATEFILE2_EXTENDED_PARAMETERS e) {
    return echt<decltype(&CreateFile2)>(Datei2)(nurLesen(z, a) ? pfad(p, Datei2) : p, z, t, a, e);
}
DWORD WINAPI meinMerkmaleW(LPCWSTR p) { return echt<decltype(&GetFileAttributesW)>(MerkmaleW)(pfad(p, MerkmaleW)); }
BOOL WINAPI meinMerkmaleExW(LPCWSTR p, GET_FILEEX_INFO_LEVELS l, LPVOID d) { return echt<decltype(&GetFileAttributesExW)>(MerkmaleExW)(pfad(p, MerkmaleExW), l, d); }
HANDLE WINAPI meinSucheW(LPCWSTR p, LPWIN32_FIND_DATAW d) { return echt<decltype(&FindFirstFileW)>(SucheW)(pfad(p, SucheW), d); }
HANDLE WINAPI meinSucheExW(LPCWSTR p, FINDEX_INFO_LEVELS l, LPVOID d, FINDEX_SEARCH_OPS o, LPVOID f, DWORD m) {
    return echt<decltype(&FindFirstFileExW)>(SucheExW)(pfad(p, SucheExW), l, d, o, f, m);
}
FILE* __cdecl meinOeffneW(const wchar_t* p, const wchar_t* a) { return echt<decltype(&_wfopen)>(OeffneW)(nurLesen(a) ? pfad(p, OeffneW) : p, a); }
errno_t __cdecl meinOeffneWs(FILE** f, const wchar_t* p, const wchar_t* a) { return echt<errno_t(__cdecl*)(FILE**, const wchar_t*, const wchar_t*)>(OeffneWs)(f, nurLesen(a) ? pfad(p, OeffneWs) : p, a); }
FILE* __cdecl meinOeffneWf(const wchar_t* p, const wchar_t* a, int t) { return echt<decltype(&_wfsopen)>(OeffneWf)(nurLesen(a) ? pfad(p, OeffneWf) : p, a, t); }
FILE* __cdecl meinOeffneA(const char* p, const char* a) { return echt<decltype(&fopen)>(OeffneA)(nurLesen(a) ? pfad(p, OeffneA) : p, a); }
errno_t __cdecl meinOeffneAs(FILE** f, const char* p, const char* a) { return echt<errno_t(__cdecl*)(FILE**, const char*, const char*)>(OeffneAs)(f, nurLesen(a) ? pfad(p, OeffneAs) : p, a); }

// Nur in der Importtabelle des Spiels. Der DLL-Name zählt nicht: Windows verteilt diese Funktionen auf api-ms-win-….dll
bool umlenken(const char* name, void* neu, void*& vorher) {
    auto* basis = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(basis + reinterpret_cast<IMAGE_DOS_HEADER*>(basis)->e_lfanew);
    const auto& v = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!v.VirtualAddress) return false;
    for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(basis + v.VirtualAddress); d->Name; ++d) {
        if (!d->OriginalFirstThunk) continue;
        auto* n = reinterpret_cast<IMAGE_THUNK_DATA*>(basis + d->OriginalFirstThunk);
        auto* z = reinterpret_cast<IMAGE_THUNK_DATA*>(basis + d->FirstThunk);
        for (; n->u1.AddressOfData; ++n, ++z) {
            if (IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal)) continue;
            if (std::strcmp(reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(basis + n->u1.AddressOfData)->Name, name) != 0) continue;
            DWORD alt;
            if (!VirtualProtect(&z->u1.Function, sizeof(void*), PAGE_READWRITE, &alt)) return false;
            vorher = reinterpret_cast<void*>(z->u1.Function);  // zuerst merken: das Spiel kann sofort aufrufen
            InterlockedExchangePointer(reinterpret_cast<void**>(&z->u1.Function), neu);
            VirtualProtect(&z->u1.Function, sizeof(void*), alt, &alt);
            return true;
        }
    }
    return false;
}

}  // namespace

bool vorbereiten(const std::wstring& ordner, bool ohneWerbung, const std::string& thema, std::string& grund) {
    const std::wstring exe = dateien::modulPfad(nullptr), seiten = exe.substr(0, exe.find_last_of(L'\\')) + L"\\data\\gui\\dist\\hbui\\";
    std::string html, js;
    if (!dateien::lesen(seiten + L"index.html", html)) { grund = "Play screen file not found"; return false; }
    // Passt die Seite noch zu unserem Anhang? Er braucht das Ende von <body>, die Farbrolle neutral20 und die Meldung beim Seitenwechsel.
    const size_t ende = html.rfind("</body>"), a = html.find("/hbui/index-"), b = a == std::string::npos ? a : html.find(".js", a);
    if (ende == std::string::npos || html.find("id=\"root\"") == std::string::npos || b == std::string::npos) { grund = "Minecraft changed the Play screen"; return false; }
    const std::string name = html.substr(a + 6, b + 3 - a - 6);
    if (!dateien::lesen(seiten + std::wstring(name.begin(), name.end()), js) || js.find("neutral20") == std::string::npos || js.find("core:router:changed") == std::string::npos) {
        grund = "Minecraft changed the Play screen";
        return false;
    }
    std::string anhang = kOreuiAnhang;
    constexpr char kPlatz[] = "@OHNE_WERBUNG@";
    anhang.replace(anhang.find(kPlatz), sizeof kPlatz - 1, ohneWerbung ? "true" : "false");
    // Farbthema: jede Farbe #rrggbb im Stil-Teil umrechnen, Weiß und Schwarz bleiben
    for (auto& t : design::kThemen) if (thema == t.id)
        for (size_t i = anhang.find('#'), stil = anhang.find("</style>"); i < stil; i = anhang.find('#', i + 1)) {
            unsigned c; char neu[8];
            if (anhang.find_first_not_of("0123456789abcdef", i + 1) < i + 7 || std::sscanf(anhang.c_str() + i + 1, "%6x", &c) != 1) continue;
            std::snprintf(neu, sizeof neu, "%06x", design::toenen(c, t));
            anhang.replace(i + 1, 6, neu);
        }
    // Ganz ans Ende: Liest das Spiel nur so viele Zeichen wie das Original hat, fehlt bloß der Anhang.
    html.insert(ende, anhang);
    const std::wstring o = ordner + L"\\oreui";
    CreateDirectoryW(o.c_str(), nullptr);
    g_kopieW = o + L"\\index.html";
    if (!dateien::schreiben(g_kopieW, html)) { grund = "Copy of the Play screen is not writable"; return false; }
    char k[1024]; BOOL ersatz = FALSE;
    const int n = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, g_kopieW.c_str(), -1, k, sizeof k, nullptr, GetACP() == CP_UTF8 ? nullptr : &ersatz);
    g_kopieA = n > 0 && !ersatz ? k : "";
    return true;
}

void einhaengen() {
    void* const neu[kWege]{meinDateiW, meinDateiA, meinDatei2, meinMerkmaleW, meinMerkmaleExW, meinSucheW, meinSucheExW, meinOeffneW, meinOeffneWs, meinOeffneWf, meinOeffneA, meinOeffneAs};
    for (int i = 0; i < kWege; ++i) if (!g_original[i] && umlenken(kName[i], neu[i], g_original[i])) ++g_gefunden;
    if (!g_gefunden) throw std::runtime_error("File functions not found");
}

std::string diagnose() {
    std::string s = "Play-Bildschirm: " + std::to_string(g_gefunden) + " Dateifunktionen umgelenkt, Seite geholt über";
    bool da = false;
    for (int i = 0; i < kWege; ++i) if (const int n = g_benutzt[i]) { s += std::string(da ? ", " : " ") + kName[i] + " " + std::to_string(n) + "x"; da = true; }
    return da ? s : s + " NICHTS (Original ist zu sehen)";
}

}  // namespace oreui
