#include "arbeit.h"
#include <windows.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <stdexcept>
#include <vector>
#include "../gemeinsam/dateien.h"

namespace fs = std::filesystem;

namespace arbeit {
namespace {

const std::string kPack = "b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10";  // wie in pack/tools/bauen.py
const wchar_t* const kQuelle = L"https://github.com/Buddy611/basalt-client/releases/latest/download";

[[noreturn]] void fehler(const std::string& s) { throw std::runtime_error(s); }

struct Orte {
    fs::path spiel, lader, mod, com, pack, packAlt;
    std::vector<fs::path> konten;  // Ordner minecraftpe jedes Kontos
};

fs::path minecraftSuchen() {
    std::vector<fs::path> orte;
    const DWORD da = GetLogicalDrives();
    for (int i = 0; i < 26; ++i) {
        const std::wstring w{static_cast<wchar_t>(L'A' + i), L':', L'\\'};
        if (!(da >> i & 1) || GetDriveTypeW(w.c_str()) != DRIVE_FIXED) continue;
        // Jedes Xbox-Laufwerk hat eine Datei .GamingRoot mit dem Namen des Spieleordners (nach 8 Bytes Kopf)
        std::string s;
        if (dateien::lesen(w + L".GamingRoot", s) && s.size() > 10) {
            std::wstring n((s.size() - 8) / 2, L'\0');
            std::memcpy(n.data(), s.data() + 8, n.size() * 2);
            n.resize(wcsnlen(n.c_str(), n.size()));
            if (!n.empty()) orte.push_back(fs::path(w) / n);
        }
        orte.push_back(fs::path(w) / L"XboxGames");
    }
    for (auto& o : orte) {
        const fs::path p = o / L"Minecraft for Windows" / L"Content";
        if (dateien::gibtEs((p / L"Minecraft.Windows.exe").wstring())) return p;
    }
    return {};
}

Orte ordner(const std::wstring& spiel) {
    Orte o;
    o.spiel = spiel;
    o.lader = o.spiel / L"wtsapi32.dll";
    o.mod = o.spiel / L"javaclient";
    const std::wstring test = dateien::umgebung(L"BC_DATEN");
    const fs::path daten = test.empty() ? fs::path(dateien::umgebung(L"APPDATA")) / L"Minecraft Bedrock" : fs::path(test);
    o.com = daten / L"Users" / L"Shared" / L"games" / L"com.mojang";
    o.pack = o.com / L"development_resource_packs" / L"basalt_client";
    o.packAlt = o.com / L"development_resource_packs" / L"bedrock_client";  // Name bis Version 1.0.0
    std::error_code e;
    for (auto& k : fs::directory_iterator(daten / L"Users", e)) {
        const fs::path p = k.path() / L"games" / L"com.mojang" / L"minecraftpe";
        if (fs::exists(p / L"options.txt", e)) o.konten.push_back(p);
    }
    return o;
}

std::string exeVersion(const fs::path& p) {
    DWORD egal;
    const DWORD n = GetFileVersionInfoSizeW(p.c_str(), &egal);
    std::vector<char> b(n);
    VS_FIXEDFILEINFO* v; UINT l;
    if (!n || !GetFileVersionInfoW(p.c_str(), 0, n, b.data()) || !VerQueryValueW(b.data(), L"\\", reinterpret_cast<void**>(&v), &l)) return "";
    return std::to_string(HIWORD(v->dwFileVersionMS)) + "." + std::to_string(LOWORD(v->dwFileVersionMS)) + "." + std::to_string(HIWORD(v->dwFileVersionLS)) + "." + std::to_string(LOWORD(v->dwFileVersionLS));
}

// ---------- Netz ----------
struct Griff {
    HINTERNET h;
    explicit Griff(HINTERNET x) : h(x) {}
    ~Griff() { if (h) WinHttpCloseHandle(h); }
    Griff(const Griff&) = delete;
    Griff& operator=(const Griff&) = delete;
    operator HINTERNET() const { return h; }
};
std::string laden(const wchar_t* name, const std::function<void(float)>& f) {
    const auto weg = [](const char* was) { fehler(std::string("Download from GitHub failed. Are you connected to the internet? (") + was + " " + std::to_string(GetLastError()) + ")"); };
    const std::wstring test = dateien::umgebung(L"BC_QUELLE"), url = (test.empty() ? std::wstring(kQuelle) : test) + L"/" + name;
    wchar_t host[256], pfad[1024];
    URL_COMPONENTS u{sizeof u};
    u.lpszHostName = host; u.dwHostNameLength = 256; u.lpszUrlPath = pfad; u.dwUrlPathLength = 1024;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &u)) weg("address");
    Griff s(WinHttpOpen(L"BasaltClientInstaller", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0));
    if (!s) weg("start");
    WinHttpSetTimeouts(s, 10000, 10000, 15000, 30000);
    Griff c(WinHttpConnect(s, host, u.nPort, 0));
    if (!c) weg("connect");
    Griff r(WinHttpOpenRequest(c, L"GET", pfad, nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
    if (!r || !WinHttpSendRequest(r, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr)) weg("connect");
    DWORD code = 0, gross = 0, n = sizeof code;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr);
    if (code != 200) fehler("Download from GitHub failed (answer " + std::to_string(code) + "). Try again later.");
    n = sizeof gross;
    if (!WinHttpQueryHeaders(r, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &gross, &n, nullptr)) gross = 0;
    std::string aus;
    char b[16384];
    for (;;) {
        if (!WinHttpReadData(r, b, sizeof b, &n)) weg("read");
        if (!n) break;
        aus.append(b, n);
        if (aus.size() > 64 * 1024 * 1024) fehler("The downloaded file is too big.");
        if (f && gross) f(static_cast<float>(aus.size()) / static_cast<float>(gross));
    }
    if (gross && aus.size() != gross) fehler("The download was interrupted. Try again.");
    return aus;
}

std::string sha256(std::string& s) {
    UCHAR h[32];
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(s.data()), static_cast<ULONG>(s.size()), h, sizeof h)) fehler("Windows could not check the download.");
    std::string t;
    for (UCHAR b : h) { char z[3]; std::snprintf(z, sizeof z, "%02x", b); t += z; }
    return t;
}

// Liest eine ZIP-Datei, deren Einträge ungepackt sind (so baut sie teilen/bauen.py)
std::map<std::string, std::string> auspacken(const std::string& z) {
    const auto kaputt = [] { fehler("The downloaded file is damaged. Try again."); };
    const auto zahl = [&](size_t o, int n) { if (o > z.size() || z.size() - o < static_cast<size_t>(n)) kaputt(); unsigned v = 0; std::memcpy(&v, z.data() + o, n); return v; };
    if (z.size() < 22) kaputt();
    size_t ende = z.size() - 22;
    while (zahl(ende, 4) != 0x06054B50) { if (!ende) kaputt(); --ende; }
    size_t o = zahl(ende + 16, 4);
    std::map<std::string, std::string> aus;
    for (unsigned i = zahl(ende + 10, 2); i; --i) {
        if (zahl(o, 4) != 0x02014B50 || zahl(o + 10, 2) != 0) kaputt();
        const unsigned gross = zahl(o + 24, 4), nl = zahl(o + 28, 2), kopf = zahl(o + 42, 4);
        if (o + 46 + nl > z.size()) kaputt();
        const std::string name = z.substr(o + 46, nl);
        // Nur einfache Pfade nach unten: nichts darf außerhalb der eigenen Ordner landen
        if (name.empty() || name.front() == '/' || name.find("..") != std::string::npos || name.find_first_of("\\:") != std::string::npos) kaputt();
        const size_t start = static_cast<size_t>(kopf) + 30 + zahl(kopf + 26, 2) + zahl(kopf + 28, 2);
        if (start > z.size() || z.size() - start < gross) kaputt();
        aus[name] = z.substr(start, gross);
        o += 46 + nl + zahl(o + 30, 2) + zahl(o + 32, 2);
    }
    return aus;
}

// ---------- Dateien ----------
[[noreturn]] void schreibFehler(DWORD e, const fs::path& p) {
    if (e == ERROR_ACCESS_DENIED) fehler("No access to the Minecraft folder. Close Minecraft, then right-click this installer and choose \"Run as administrator\".");
    if (e == ERROR_SHARING_VIOLATION) fehler("A file is still in use. Close Minecraft completely and try again.");
    const auto n = p.filename().u8string();
    fehler("Could not change " + std::string(n.begin(), n.end()) + " (error " + std::to_string(e) + ").");
}
void schreibe(const fs::path& p, const std::string& s) { if (!dateien::schreiben(p.wstring(), s)) schreibFehler(GetLastError(), p); }
void anlegen(const fs::path& p) { std::error_code e; fs::create_directories(p, e); if (e) schreibFehler(static_cast<DWORD>(e.value()), p); }
void weg(const fs::path& p) { std::error_code e; fs::remove_all(p, e); if (e) schreibFehler(static_cast<DWORD>(e.value()), p); }

void mussZuSein() {
    if (!dateien::umgebung(L"BC_SPIEL").empty()) return;
    PROCESSENTRY32W p{sizeof p};
    const HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    bool laeuft = false;
    if (h != INVALID_HANDLE_VALUE) {
        for (BOOL ok = Process32FirstW(h, &p); ok; ok = Process32NextW(h, &p)) laeuft = laeuft || !_wcsicmp(p.szExeFile, L"Minecraft.Windows.exe");
        CloseHandle(h);
    }
    if (laeuft) fehler("Minecraft is still running. Close it completely and try again.");
}

json::Wert packListe(const fs::path& p) {
    json::Wert l;
    std::string s;
    l.art = json::Wert::Liste;
    if (!dateien::gibtEs(p.wstring())) return l;
    if (!dateien::lesen(p.wstring(), s) || !json::lesen(s, l) || l.art != json::Wert::Liste) fehler("Minecraft's resource pack list is not readable (global_resource_packs.json).");
    return l;
}
bool unseres(const json::Wert& e) { return e.text("pack_id") == kPack; }
bool drin(const json::Wert& l) { for (auto& e : l.liste) if (unseres(e)) return true; return false; }
void packListeSchreiben(const fs::path& p, const json::Wert& l) {
    if (dateien::gibtEs(p.wstring())) CopyFileW(p.c_str(), (p.wstring() + L".vorher").c_str(), FALSE);
    std::string s;
    json::schreiben(l, s);
    schreibe(p, s + "\n");
}

}  // namespace

Lage nachsehen() {
    Lage l;
    const std::wstring test = dateien::umgebung(L"BC_SPIEL");
    l.spiel = test.empty() ? minecraftSuchen().wstring() : test;
    if (!l.spiel.empty()) {
        const Orte o = ordner(l.spiel);
        l.drauf = dateien::gibtEs(o.mod.wstring());
        l.ist = exeVersion(o.spiel / L"Minecraft.Windows.exe");
        if (l.drauf && (!dateien::lesen((o.mod / L"version.txt").wstring(), l.alt) || l.alt.empty())) l.alt = "unknown";
        while (!l.alt.empty() && static_cast<unsigned char>(l.alt.back()) <= ' ') l.alt.pop_back();
    }
    try {
        json::Wert v;
        const std::string s = laden(L"version.json", nullptr);
        if (!json::lesen(s, v) || v.text("version").empty() || v.text("sha256").size() != 64) fehler("GitHub sent an unreadable answer. Try again later.");
        l.neu = v.text("version"); l.fuer = v.text("minecraft"); l.sha = v.text("sha256"); l.installer = v.zahl("installer", kFassung);
    } catch (const std::exception& e) { l.netzFehler = e.what(); }
    return l;
}

void installieren(const Lage& l, Fortschritt f) {
    if (l.spiel.empty()) fehler("Minecraft was not found. Install \"Minecraft for Windows\" from the Xbox app first.");
    if (!l.netzFehler.empty()) fehler(l.netzFehler);
    mussZuSein();
    const Orte o = ordner(l.spiel);
    if (!dateien::gibtEs(o.com.wstring()) || o.konten.empty()) fehler("Start Minecraft once, sign in, close it and then install again.");
    if (dateien::gibtEs(o.lader.wstring()) && !l.drauf) fehler("There is already another mod in the game folder (wtsapi32.dll). Remove it first.");

    f("Downloading...", 0);
    std::string zip = laden(L"BasaltClient.zip", [f](float a) { f("Downloading...", a * .8f); });
    if (sha256(zip) != l.sha) fehler("The downloaded file is damaged. Try again.");
    const auto inhalt = auspacken(zip);
    for (const char* n : {"wtsapi32.dll", "client.dll", "BasaltRestart.exe", "Monocraft-LICENSE.txt", "pack/manifest.json"}) if (!inhalt.contains(n)) fehler(std::string("Missing file: ") + n);
    json::Wert manifest;
    const json::Wert* kopf = json::lesen(inhalt.at("pack/manifest.json"), manifest) ? manifest.finde("header") : nullptr;
    const json::Wert* version = kopf ? kopf->finde("version") : nullptr;
    if (!version) fehler("The downloaded file is damaged. Try again.");

    f("Installing...", .85f);
    mussZuSein();
    anlegen(o.mod);
    schreibe(o.mod / L"client.dll", inhalt.at("client.dll"));
    schreibe(o.mod / L"BasaltRestart.exe", inhalt.at("BasaltRestart.exe"));
    schreibe(o.mod / L"Monocraft-LICENSE.txt", inhalt.at("Monocraft-LICENSE.txt"));
    schreibe(o.lader, inhalt.at("wtsapi32.dll"));
    weg(o.pack); weg(o.packAlt);
    for (auto& [n, s] : inhalt) {
        if (!n.starts_with("pack/") || n.back() == '/') continue;
        const fs::path p = o.pack / fs::path(n.substr(5));
        anlegen(p.parent_path());
        schreibe(p, s);
    }
    f("Installing...", .95f);
    for (auto& k : o.konten) {
        const fs::path p = k / L"global_resource_packs.json";
        json::Wert liste = packListe(p);
        if (l.drauf && !drin(liste)) continue;  // beim Aktualisieren bleibt „Basalt UI“ aus, wenn es ausgeschaltet war
        std::erase_if(liste.liste, unseres);
        json::Wert e;
        e["pack_id"] = json::Wert(kPack);
        e["version"] = *version;
        liste.liste.insert(liste.liste.begin(), e);
        packListeSchreiben(p, liste);
    }
    schreibe(o.mod / L"version.txt", l.neu);
    // Windows Defender löscht Verdächtiges sofort: lieber hier merken als im Spiel
    if (!dateien::gibtEs(o.lader.wstring()) || !dateien::gibtEs((o.mod / L"client.dll").wstring()) || !dateien::gibtEs((o.mod / L"BasaltRestart.exe").wstring())) fehler("A file disappeared right after installing. Your antivirus may have removed it.");
    f("Done", 1);
}

void entfernen(const Lage& l, Fortschritt f) {
    if (l.spiel.empty() || !l.drauf) fehler("Basalt Client is not installed.");
    mussZuSein();
    f("Removing...", .2f);
    const Orte o = ordner(l.spiel);
    for (auto& k : o.konten) {
        const fs::path p = k / L"global_resource_packs.json";
        json::Wert liste = packListe(p);
        if (!drin(liste)) continue;
        std::erase_if(liste.liste, unseres);
        packListeSchreiben(p, liste);
    }
    weg(o.pack); weg(o.packAlt);
    weg(o.lader);
    weg(o.mod);
    f("Done", 1);
}

}  // namespace arbeit
