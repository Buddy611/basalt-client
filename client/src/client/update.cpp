#include "update.h"
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <winhttp.h>
#include <array>
#include <atomic>
#include <mutex>
#include <optional>
#include "../gemeinsam/dateien.h"
#include "teile.h"

namespace update {
namespace {

const wchar_t* const kDatei = L"https://github.com/Buddy611/basalt-client/releases/latest/download/version.json";
const wchar_t* const kSeite = L"https://github.com/Buddy611/basalt-client/releases/latest";
constexpr int kWartezeit = 5000;  // ms je Schritt
constexpr size_t kHoechstens = 64 * 1024;

std::mutex g_sperre;
std::string g_neu;
std::atomic<bool> g_laeuft{false}, g_fertig{false};
std::function<void(const std::string&)> g_defekt;

struct Griff {
    HINTERNET h;
    explicit Griff(HINTERNET x) : h(x) {}
    ~Griff() { if (h) WinHttpCloseHandle(h); }
    Griff(const Griff&) = delete;
    Griff& operator=(const Griff&) = delete;
    operator HINTERNET() const { return h; }
};

using Version = std::array<int, 3>;
std::optional<Version> lesen(const std::string& s) {  // genau „Zahl.Zahl.Zahl“
    Version v{};
    size_t teil = 0, ziffern = 0;
    for (char c : s) {
        if (c == '.') { if (!ziffern || ++teil > 2) return {}; ziffern = 0; }
        else if (c >= '0' && c <= '9' && ++ziffern < 6) v[teil] = v[teil] * 10 + (c - '0');
        else return {};
    }
    if (teil != 2 || !ziffern) return {};
    return v;
}

// Im Test nur mit eigener Adresse, sonst würde jeder Testlauf bei GitHub nachfragen
std::wstring adresse() {
    if (dateien::umgebung(L"JAVACLIENT_TESTORDNER").empty()) return kDatei;
    const std::wstring t = dateien::umgebung(L"BC_QUELLE");
    return t.empty() ? L"" : t + L"/version.json";
}

bool laden(const std::wstring& url, std::string& aus, std::string& grund) {
    const auto weg = [&](const char* was) { grund = std::string(was) + " " + std::to_string(GetLastError()); return false; };
    wchar_t host[256], pfad[1024];
    URL_COMPONENTS u{sizeof u};
    u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = pfad; u.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &u)) return weg("Adresse");
    Griff s(WinHttpOpen(L"BasaltClient", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    if (!s) return weg("Start");
    WinHttpSetTimeouts(s, kWartezeit, kWartezeit, kWartezeit, kWartezeit);
    Griff c(WinHttpConnect(s, host, u.nPort, 0));
    if (!c) return weg("Verbindung");
    Griff r(WinHttpOpenRequest(c, L"GET", pfad, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
    if (!r || !WinHttpSendRequest(r, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) return weg("Verbindung");
    DWORD code = 0, n = sizeof code;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr);
    if (code != 200) { grund = "Antwort " + std::to_string(code); return false; }
    char b[4096];
    for (;;) {
        if (!WinHttpReadData(r, b, sizeof b, &n)) return weg("Lesen");
        if (!n) return true;
        aus.append(b, n);
        if (aus.size() > kHoechstens) { grund = "Antwort zu groß"; return false; }
    }
}

void arbeiten() {
    const std::wstring ordner = dateien::datenOrdner(), url = adresse();
    if (url.empty()) return;
    std::string s, grund;
    if (!laden(url, s, grund)) { dateien::log(ordner, "Update-Prüfung: GitHub nicht erreichbar (" + grund + ")"); return; }
    json::Wert w;
    const std::string v = json::lesen(s, w) && w.art == json::Wert::Objekt ? w.text("version") : "";
    if (!lesen(v)) { dateien::log(ordner, "Update-Prüfung: Antwort unlesbar"); return; }
    g_fertig = true;
    const bool da = neuer(v, BASALT_VERSION);
    dateien::log(ordner, "Update-Prüfung: neueste Version " + v + (da ? ", Update verfügbar" : ", nichts zu tun"));
    if (da) { std::lock_guard l(g_sperre); g_neu = v; }
}
DWORD WINAPI faden(void*) {
    std::string grund;
    const bool ok = teile::geschuetzt(arbeiten, grund);
    g_laeuft = false;
    if (!ok) g_defekt(grund);
    return 0;
}
DWORD WINAPI browser(void*) {  // eigener Faden: ShellExecute kann dauern und würde sonst das Bild anhalten
    std::string grund;
    teile::geschuetzt([] {
        if (!dateien::umgebung(L"JAVACLIENT_TESTORDNER").empty()) { dateien::log(dateien::datenOrdner(), "würde jetzt öffnen: Download-Seite"); return; }
        const HRESULT h = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        const auto r = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", kSeite, nullptr, nullptr, SW_SHOWNORMAL));
        if (r <= 32) dateien::log(dateien::datenOrdner(), "Download-Seite ließ sich nicht öffnen: " + std::to_string(r));
        if (SUCCEEDED(h)) CoUninitialize();
    }, grund);
    return 0;
}
bool los(LPTHREAD_START_ROUTINE f) {
    const HANDLE h = CreateThread(nullptr, 0, f, nullptr, 0, nullptr);
    if (h) CloseHandle(h);
    return h != nullptr;
}

}  // namespace

bool neuer(const std::string& a, const std::string& b) {
    const auto x = lesen(a), y = lesen(b);
    return x && y && *x > *y;
}
void pruefen(std::function<void(const std::string&)> defekt) {
    if (g_fertig || g_laeuft.exchange(true)) return;
    g_defekt = std::move(defekt);
    if (!los(faden)) { g_laeuft = false; throw std::runtime_error("Could not start"); }
}
std::string gefunden() { std::lock_guard l(g_sperre); return g_neu; }
void seiteOeffnen() { los(browser); }

}  // namespace update
