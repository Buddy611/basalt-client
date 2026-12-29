#include "arbeit.h"
#include <windows.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <winhttp.h>
#include <shlobj.h>
#include <wrl/client.h>
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <stdexcept>
#include <vector>
#include "../gemeinsam/dateien.h"
#include "../gemeinsam/optionen.h"
#include "skins.h"

namespace fs = std::filesystem;

namespace arbeit {
namespace {

const std::string kPack = "b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10";  // wie in pack/tools/bauen.py
const wchar_t* const kQuelle = L"https://github.com/Buddy611/basalt-client/releases/latest/download";

[[noreturn]] void fehler(const std::string& s) { throw std::runtime_error(s); }

struct Orte {
    fs::path spiel, lader, mod, aus, merker, com, pack, packAlt;  // aus = Lader, solange die Mod ausgeschaltet ist. merker = Konten, bei denen das Pack dabei an war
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

fs::path datenVon() {
    const std::wstring test = dateien::umgebung(L"BC_DATEN");
    return test.empty() ? fs::path(dateien::umgebung(L"APPDATA")) / L"Minecraft Bedrock" : fs::path(test);
}
Orte ordner(const std::wstring& spiel) {
    Orte o;
    o.spiel = spiel;
    o.lader = o.spiel / L"wtsapi32.dll";
    o.mod = o.spiel / L"javaclient";
    o.aus = o.mod / L"wtsapi32.aus";
    o.merker = o.mod / L"packs-aus.json";
    const fs::path daten = datenVon();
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

const wchar_t* const kLauncher = L"Basalt Client.exe";
fs::path ordnerVon(const KNOWNFOLDERID& id) {
    PWSTR p = nullptr;
    const bool ok = SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p));
    const fs::path r = ok ? fs::path(p) : fs::path();
    CoTaskMemFree(p);
    return r;
}
std::vector<fs::path> verknuepfungen() {
    std::vector<fs::path> r;
    const std::wstring test = dateien::umgebung(L"BC_LAUNCHER");
    for (auto& o : test.empty() ? std::vector{ordnerVon(FOLDERID_Programs), ordnerVon(FOLDERID_Desktop)} : std::vector{fs::path(test) / L"start", fs::path(test) / L"desktop"}) if (!o.empty()) r.push_back(o / L"Basalt Client.lnk");
    return r;
}
// Eine laufende Datei lässt sich nicht löschen, aber umbenennen
void beiseite(const fs::path& p) {
    if (!dateien::gibtEs(p.wstring())) return;
    if (DeleteFileW(p.c_str())) return;
    wchar_t temp[MAX_PATH + 1];
    const std::wstring n = L"basalt-launcher-" + std::to_wstring(GetTickCount64()) + L".old";
    if (GetTempPathW(MAX_PATH + 1, temp) && MoveFileExW(p.c_str(), (std::wstring(temp) + n).c_str(), 0)) return;  // anderes Laufwerk: daneben liegen lassen
    if (!MoveFileExW(p.c_str(), (p.parent_path() / n).c_str(), 0)) fehler("The launcher could not be replaced (error " + std::to_string(GetLastError()) + ").");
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
    if (e == ERROR_ACCESS_DENIED) fehler("No access to the Minecraft folder. Close Minecraft, then right-click this launcher and choose \"Run as administrator\".");
    if (e == ERROR_SHARING_VIOLATION) fehler("A file is still in use. Close Minecraft completely and try again.");
    const auto n = p.filename().u8string();
    fehler("Could not change " + std::string(n.begin(), n.end()) + " (error " + std::to_string(e) + ").");
}
void schreibe(const fs::path& p, const std::string& s) { if (!dateien::schreiben(p.wstring(), s)) schreibFehler(GetLastError(), p); }
void anlegen(const fs::path& p) { std::error_code e; fs::create_directories(p, e); if (e) schreibFehler(static_cast<DWORD>(e.value()), p); }
void weg(const fs::path& p) { std::error_code e; fs::remove_all(p, e); if (e) schreibFehler(static_cast<DWORD>(e.value()), p); }

}  // namespace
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

namespace {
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

void packEintragen(const fs::path& p, const json::Wert& version) {
    json::Wert liste = packListe(p), e;
    std::erase_if(liste.liste, unseres);
    e["pack_id"] = json::Wert(kPack);
    e["version"] = version;
    liste.liste.insert(liste.liste.begin(), e);
    packListeSchreiben(p, liste);
}
void packAustragen(const fs::path& p) {
    json::Wert liste = packListe(p);
    if (!drin(liste)) return;
    std::erase_if(liste.liste, unseres);
    packListeSchreiben(p, liste);
}
std::string konto(const fs::path& k) { const auto n = k.parent_path().parent_path().parent_path().filename().u8string(); return {n.begin(), n.end()}; }
void verschiebe(const fs::path& von, const fs::path& nach) { if (!MoveFileExW(von.c_str(), nach.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) schreibFehler(GetLastError(), von); }

}  // namespace

Lage nachsehen() {
    Lage l;
    l.launcher = !launcherOrt().empty() && dateien::gibtEs(launcherOrt());
    const std::wstring test = dateien::umgebung(L"BC_SPIEL");
    l.spiel = test.empty() ? minecraftSuchen().wstring() : test;
    if (!l.spiel.empty()) {
        const Orte o = ordner(l.spiel);
        l.drauf = dateien::gibtEs(o.mod.wstring());
        l.ohneLauncher = dateien::gibtEs((o.mod / L"ohne-launcher.txt").wstring());
        l.an = !l.drauf || dateien::gibtEs(o.lader.wstring());
        l.ist = exeVersion(o.spiel / L"Minecraft.Windows.exe");
        if (l.drauf && (!dateien::lesen((o.mod / L"version.txt").wstring(), l.alt) || l.alt.empty())) l.alt = "unknown";
        while (!l.alt.empty() && static_cast<unsigned char>(l.alt.back()) <= ' ') l.alt.pop_back();
    }
    try {
        json::Wert v;
        const std::string s = laden(L"version.json", nullptr);
        if (!json::lesen(s, v) || v.text("version").empty() || v.text("sha256").size() != 64) fehler("GitHub sent an unreadable answer. Try again later.");
        l.neu = v.text("version"); l.fuer = v.text("minecraft"); l.sha = v.text("sha256"); l.installer = v.zahl("installer", kFassung);
        l.launcherSha = v.text("launcher");
        if (const json::Wert* c = v.finde("changelog")) for (auto& e : c->liste) {
            Neues n{e.text("version"), e.text("date"), {}};
            if (const json::Wert* p = e.finde("changes")) for (auto& z : p->liste) if (z.art == json::Wert::Text) n.punkte.push_back(z.t);
            if (!n.version.empty()) l.neues.push_back(std::move(n));
        }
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
    const fs::path& lader = !dateien::gibtEs(o.lader.wstring()) && dateien::gibtEs(o.aus.wstring()) ? o.aus : o.lader;  // ausgeschaltet bleibt ausgeschaltet
    schreibe(lader, inhalt.at("wtsapi32.dll"));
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
        if (l.drauf && !drin(packListe(p))) continue;  // beim Aktualisieren bleibt „Basalt UI“ aus, wenn es ausgeschaltet war
        packEintragen(p, *version);
    }
    schreibe(o.mod / L"version.txt", l.neu);
    // Windows Defender löscht Verdächtiges sofort: lieber hier merken als im Spiel
    if (!dateien::gibtEs(lader.wstring()) || !dateien::gibtEs((o.mod / L"client.dll").wstring()) || !dateien::gibtEs((o.mod / L"BasaltRestart.exe").wstring())) fehler("A file disappeared right after installing. Your antivirus may have removed it.");
    f("Done", 1);
}

void entfernen(const Lage& l, bool daten, Fortschritt f) {
    if (l.spiel.empty() || !l.drauf) fehler("Basalt Client is not installed.");
    mussZuSein();
    f("Removing...", .2f);
    const Orte o = ordner(l.spiel);
    skins::aufraeumen();
    for (auto& k : o.konten) packAustragen(k / L"global_resource_packs.json");
    weg(o.pack); weg(o.packAlt);
    if (daten) {  // vor der Mod: geht es schief, bleibt „Uninstall“ für einen zweiten Versuch da. Nur unser eigener Ordner, nie der von Minecraft
        const fs::path d = datenOrdner();
        std::error_code e;
        if (d.is_absolute()) fs::remove_all(d, e);
        if (e || !d.is_absolute()) fehler("Your data could not be deleted completely. Close programs that use it and try again.");
    }
    weg(o.lader);
    weg(o.mod);
    if (const std::wstring p = launcherOrt(); !p.empty()) {
        for (auto& v : verknuepfungen()) DeleteFileW(v.c_str());
        beiseite(p);
        RemoveDirectoryW(fs::path(p).parent_path().c_str());  // nur wenn er leer ist
    }
    f("Done", 1);
}

std::wstring launcherOrt() {
    const std::wstring test = dateien::umgebung(L"BC_LAUNCHER");
    if (!test.empty()) return (fs::path(test) / kLauncher).wstring();
    if (!dateien::umgebung(L"BC_SPIEL").empty()) return L"";
    const fs::path o = ordnerVon(FOLDERID_LocalAppData);
    return o.empty() ? L"" : (o / L"Programs" / L"Basalt Client" / kLauncher).wstring();
}
bool imLauncher() { return !launcherOrt().empty() && !_wcsicmp(dateien::modulPfad(nullptr).c_str(), launcherOrt().c_str()); }
void launcherAnlegen() {
    const fs::path p = launcherOrt();
    if (p.empty() || imLauncher()) return;
    const std::string da = exeVersion(p);
    if (da.empty() || std::atoi(da.c_str()) <= kFassung) {  // nie durch einen älteren ersetzen
        std::string ich;
        if (!dateien::lesen(dateien::modulPfad(nullptr), ich)) fehler("The launcher could not be copied.");
        anlegen(p.parent_path());
        beiseite(p);
        schreibe(p, ich);
    }
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool ok = false;
    for (auto& v : verknuepfungen()) {
        Microsoft::WRL::ComPtr<IShellLinkW> s;
        Microsoft::WRL::ComPtr<IPersistFile> d;
        std::error_code e;
        fs::create_directories(v.parent_path(), e);
        ok = (SUCCEEDED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&s))) && SUCCEEDED(s->SetPath(p.c_str())) && SUCCEEDED(s->SetWorkingDirectory(p.parent_path().c_str())) &&
              SUCCEEDED(s->SetDescription(L"Basalt Client Launcher")) && SUCCEEDED(s.As(&d)) && SUCCEEDED(d->Save(v.c_str(), TRUE))) || ok;
    }
    if (SUCCEEDED(com)) CoUninitialize();
    if (!ok) fehler("The launcher is installed, but Windows did not allow a shortcut to it.");
}
void ohneLauncher(const Lage& l, bool ja) {
    const fs::path p = ordner(l.spiel).mod / L"ohne-launcher.txt";
    if (ja) schreibe(p, "Installed without the launcher\n"); else DeleteFileW(p.c_str());
}
bool launcherErneuern(const Lage& l) {
    if (l.installer <= kFassung || l.launcherSha.size() != 64 || !imLauncher()) return false;
    std::string exe = laden(L"Basalt.Client.Installer.exe", nullptr);
    if (sha256(exe) != l.launcherSha) fehler("The downloaded launcher is damaged. Try again.");
    const fs::path p = launcherOrt();
    const std::wstring neu = p.wstring() + L".download";
    schreibe(neu, exe);
    beiseite(p);
    verschiebe(neu, p);
    return true;
}

void schalten(const Lage& l, bool an) {
    if (l.spiel.empty() || !l.drauf) fehler("Basalt Client is not installed.");
    mussZuSein();
    const Orte o = ordner(l.spiel);
    json::Wert konten;
    std::string s;
    if (!dateien::lesen(o.merker.wstring(), s) || !json::lesen(s, konten) || konten.art != json::Wert::Liste) { konten = {}; konten.art = json::Wert::Liste; }
    const auto gemerkt = [&](const fs::path& k) { for (auto& e : konten.liste) if (e.t == konto(k)) return true; return false; };
    if (!an) {
        for (auto& k : o.konten) if (!gemerkt(k) && drin(packListe(k / L"global_resource_packs.json"))) konten.liste.push_back(json::Wert(konto(k)));
        s.clear();
        json::schreiben(konten, s);
        schreibe(o.merker, s + "\n");
        if (dateien::gibtEs(o.lader.wstring())) verschiebe(o.lader, o.aus);
        for (auto& k : o.konten) packAustragen(k / L"global_resource_packs.json");
        return;
    }
    if (!dateien::gibtEs(o.lader.wstring())) {
        if (!dateien::gibtEs(o.aus.wstring())) fehler("A file is missing (wtsapi32.dll). Click \"Repair\" to get it back.");
        verschiebe(o.aus, o.lader);
    }
    json::Wert manifest;
    const json::Wert* kopf = dateien::jsonLesen((o.pack / L"manifest.json").wstring(), manifest) ? manifest.finde("header") : nullptr;
    const json::Wert* version = kopf ? kopf->finde("version") : nullptr;
    if (!version && !konten.liste.empty()) fehler("The Basalt UI pack is missing. Click \"Repair\" to get it back.");
    for (auto& k : o.konten) if (gemerkt(k)) packEintragen(k / L"global_resource_packs.json", *version);
    weg(o.merker);
}

std::wstring datenOrdner() { return (datenVon() / L"javaclient").wstring(); }
std::wstring skinPack() { return (datenVon() / L"Users" / L"Shared" / L"games" / L"com.mojang" / L"development_skin_packs" / L"basalt_skins").wstring(); }
std::wstring optionen() {
    fs::path best;
    fs::file_time_type zeit{};
    std::error_code e;
    for (auto& k : ordner(L"").konten) if (const auto t = fs::last_write_time(k / L"options.txt", e); !e && (best.empty() || t > zeit)) { best = k / L"options.txt"; zeit = t; }
    return best.wstring();
}
std::string spielerName() {
    json::Wert namen;  // schreibt die Mod, sobald man in einer Welt ist
    if (dateien::jsonLesen(datenOrdner() + L"\\spielername.json", namen)) if (const std::string n = namen.text(neustart::konto(optionen())); !n.empty()) return n;
    if (!dateien::umgebung(L"BC_DATEN").empty()) return "Player";
    wchar_t n[64]{};
    for (auto* w : {L"ModernGamertag", L"Gamertag"}) {
        DWORD l = sizeof n;
        if (!RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\XboxLive", w, RRF_RT_REG_SZ, nullptr, n, &l) && n[0]) { const auto u = fs::path(n).u8string(); return {u.begin(), u.end()}; }
    }
    return "";
}
Aussehen aussehen() {
    json::Wert w;
    const json::Wert* a = dateien::jsonLesen(datenOrdner() + L"\\einstellungen.json", w) ? w.finde("aussehen") : nullptr;
    return a ? Aussehen{a->text("thema", "basalt"), static_cast<unsigned>(a->zahl("farbe", 0xA6A3A0)) & 0xFFFFFF, a->wahr("bewegung", true)} : Aussehen{};
}
void thema(const std::string& id, unsigned farbe) {
    mussZuSein();  // sonst überschreibt die Mod es wieder
    const std::wstring p = datenOrdner() + L"\\einstellungen.json";
    json::Wert w;
    if (dateien::gibtEs(p) && !dateien::jsonLesen(p, w)) fehler("The settings of Basalt Client are not readable.");
    if (w.art != json::Wert::Objekt) w = json::Wert::neuesObjekt();
    w["aussehen"]["thema"] = json::Wert(id); w["aussehen"]["farbe"] = json::Wert(static_cast<int>(farbe));
    std::string s;
    json::schreiben(w, s);
    anlegen(datenOrdner());
    schreibe(p, s);
}

// Dasselbe wie der Wechsel im Mod-Menü (aktivieren() in menue.cpp), nur bei geschlossenem Spiel und deshalb ohne Helfer
// Ist Basalt UI beim zuletzt benutzten Konto an? Bei ausgeschalteter Mod steht das Pack nicht in Minecrafts Liste, sondern in unserem Merker
bool uiAn() {
    const fs::path op = optionen();
    const std::wstring test = dateien::umgebung(L"BC_SPIEL"), spiel = test.empty() ? minecraftSuchen().wstring() : test;
    const Orte o = ordner(spiel);
    if (op.empty() || spiel.empty() || !dateien::gibtEs(o.mod.wstring())) return false;
    if (dateien::gibtEs(o.lader.wstring())) return drin(packListe(op.parent_path() / L"global_resource_packs.json"));
    json::Wert merker;
    const std::string ich = konto(op.parent_path());
    return dateien::jsonLesen(o.merker.wstring(), merker) && std::any_of(merker.liste.begin(), merker.liste.end(), [&](const auto& q) { return q.t == ich; });
}
Profile profile() {
    json::Wert w;
    const std::wstring d = datenOrdner() + L"\\profile.json";
    Profile p;
    p.inhalt.emplace_back();
    dateien::jsonLesen(datenOrdner() + L"\\einstellungen.json", p.inhalt[0].client);
    try { p.inhalt[0].ui = uiAn(); } catch (const std::exception&) {}
    if (!dateien::jsonLesen(d, w) && !dateien::jsonLesen(d + L".sicherung", w)) return p;
    if (const json::Wert* l = w.finde("liste")) for (auto& e : l->liste) if (!e.text("name").empty()) { p.namen.push_back(e.text("name")); 
        const json::Wert *c = e.finde("client"), *mc = e.finde("minecraft");
        p.inhalt.push_back({c ? *c : json::Wert(), e.wahr("basaltUi"), w.wahr("mitMinecraft", true) && mc && !mc->objekt.empty()});
        if (p.namen.back() == w.text("aktiv")) { p.an = p.namen.back(); p.inhalt.back().client = p.inhalt[0].client; p.inhalt.back().ui = p.inhalt[0].ui; }  // das aktive ist immer so, wie es gerade eingestellt ist
    }
    return p;
}
void profilWaehlen(const std::string& name) {
    mussZuSein();
    const std::wstring ort = datenOrdner(), pd = ort + L"\\profile.json", ed = ort + L"\\einstellungen.json";
    json::Wert w, e, liegt;
    if (!dateien::jsonLesen(pd, w) && !dateien::jsonLesen(pd + L".sicherung", w)) fehler("The profiles are not readable.");
    if (!dateien::jsonLesen(ed, e) || e.art != json::Wert::Objekt) fehler("The settings of Basalt Client are not readable. Start Minecraft once.");
    auto& liste = w["liste"].liste;
    const auto suche = [&](const std::string& n) -> json::Wert* { if (!n.empty()) for (auto& q : liste) if (q.text("name") == n) return &q; return nullptr; };
    json::Wert* neu = suche(name);
    if (!name.empty() && (!neu || !neu->finde("client"))) fehler("This profile is no longer there.");

    // Letzte Änderungen ins bisherige Profil, genau wie die Mod es beim Wechsel macht
    const fs::path op = optionen(), konto1 = op.empty() ? op : op.parent_path(), pl = konto1 / L"global_resource_packs.json";
    std::string opt;
    if (!op.empty() && !dateien::lesen(op.wstring(), opt)) fehler("Minecraft's settings are not readable.");
    const bool mit = w.wahr("mitMinecraft", true) && !opt.empty();
    std::string gehoert = w.text("aktiv");  // Profil, dem Minecrafts Einstellungen gerade gehören
    if (dateien::jsonLesen(neustart::nachtragDatei(ort), liegt)) if (json::Wert* q = suche(liegt.text("von")); q && liegt.finde("werte") && mit) (*q)["minecraft"] = *liegt.finde("werte");
    liegt = {};
    if (dateien::jsonLesen(neustart::auftrag(ort), liegt)) if (const json::Wert* v = liegt.finde("werte"); v && !v->objekt.empty()) gehoert = liegt.text("von");
    // Ausgeschaltet steht das Pack nicht in Minecrafts Liste, sondern in unserem Merker
    const std::wstring test = dateien::umgebung(L"BC_SPIEL"), spiel = test.empty() ? minecraftSuchen().wstring() : test;
    const Orte o = ordner(spiel);
    const bool drauf = !spiel.empty() && dateien::gibtEs(o.mod.wstring()) && !konto1.empty(), aus = drauf && !dateien::gibtEs(o.lader.wstring());
    json::Wert merker, manifest;
    if (!dateien::jsonLesen(o.merker.wstring(), merker) || merker.art != json::Wert::Liste) { merker = {}; merker.art = json::Wert::Liste; }
    const std::string ich = konto1.empty() ? "" : konto(konto1);
    const bool ui = drauf && uiAn();
    if (json::Wert* q = suche(w.text("aktiv"))) {
        json::Wert c = json::Wert::neuesObjekt();
        for (auto* k : {"teile", "aussehen", "serverSicher"}) if (const json::Wert* v = e.finde(k)) c[k] = *v;
        (*q)["client"] = c;
        if (drauf) (*q)["basaltUi"] = json::Wert(ui);
    }
    if (json::Wert* q = mit ? suche(gehoert) : nullptr) (*q)["minecraft"] = neustart::auslesen(opt);

    w["aktiv"] = json::Wert(name);
    std::string text;
    if (neu) {
        for (auto& [k, v] : neu->finde("client")->objekt) e[k] = v;
        if (const json::Wert* m = neu->finde("minecraft"); mit && m) {
            int n = 0;
            const std::string fertig = neustart::eintragen(opt, *m, n);
            if (n) { schreibe(fs::path(ort) / L"options.sicherung.txt", opt); schreibe(op, fertig); }
        }
        const bool soll = neu->wahr("basaltUi");
        if (drauf && soll != ui) {
            const json::Wert* kopf = dateien::jsonLesen((o.pack / L"manifest.json").wstring(), manifest) ? manifest.finde("header") : nullptr;
            const json::Wert* version = kopf ? kopf->finde("version") : nullptr;
            if (aus) {
                std::erase_if(merker.liste, [&](const auto& q) { return q.t == ich; });
                if (soll) merker.liste.push_back(json::Wert(ich));
                json::schreiben(merker, text); schreibe(o.merker, text + "\n"); text.clear();
            } else if (!soll) packAustragen(pl);
            else if (version) packEintragen(pl, *version);
            else fehler("The Basalt UI pack is missing. Click \"Repair\" in the settings to get it back.");
        }
        CopyFileW(ed.c_str(), (ed + L".sicherung").c_str(), FALSE);
        json::schreiben(e, text); schreibe(ed, text); text.clear();
    }
    CopyFileW(pd.c_str(), (pd + L".sicherung").c_str(), FALSE);
    json::schreiben(w, text); schreibe(pd, text);
    DeleteFileW(neustart::auftrag(ort).c_str()); DeleteFileW(neustart::nachtragDatei(ort).c_str());  // beides ist jetzt erledigt
}

}  // namespace arbeit
