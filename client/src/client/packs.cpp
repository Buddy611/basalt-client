#include "packs.h"
#include "../gemeinsam/dateien.h"

namespace packs {
namespace {

const std::string kPack = "b0dd71c1-7a3e-4c52-9d1f-5e2a8c6f4b10";  // wie in pack/tools/bauen.py

std::wstring nutzerOrdner() {
    const std::wstring test = dateien::umgebung(L"JAVACLIENT_TESTORDNER");
    return (test.empty() ? dateien::umgebung(L"APPDATA") + L"\\Minecraft Bedrock" : test) + L"\\Users";
}
std::vector<std::wstring> ordnerIn(const std::wstring& p) {
    std::vector<std::wstring> r;
    WIN32_FIND_DATAW d;
    HANDLE f = FindFirstFileW((p + L"\\*").c_str(), &d);
    if (f == INVALID_HANDLE_VALUE) return r;
    do if ((d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && d.cFileName[0] != L'.') r.push_back(p + L"\\" + d.cFileName);
    while (FindNextFileW(f, &d));
    FindClose(f);
    return r;
}
std::wstring kontoOrdner() {  // zuletzt benutztes Minecraft-Konto
    std::wstring beste;
    ULONGLONG zeit = 0;
    for (auto& n : ordnerIn(nutzerOrdner())) {
        const std::wstring o = n + L"\\games\\com.mojang\\minecraftpe\\";
        WIN32_FILE_ATTRIBUTE_DATA a{};
        if (!GetFileAttributesExW((o + L"options.txt").c_str(), GetFileExInfoStandard, &a)) continue;
        const ULONGLONG t = static_cast<ULONGLONG>(a.ftLastWriteTime.dwHighDateTime) << 32 | a.ftLastWriteTime.dwLowDateTime;
        if (t >= zeit) { zeit = t; beste = o; }
    }
    return beste;
}
std::wstring liste() { const std::wstring o = kontoOrdner(); return o.empty() ? o : o + L"global_resource_packs.json"; }
bool version(json::Wert& aus, std::wstring* ordner = nullptr) {
    for (auto& n : ordnerIn(nutzerOrdner()))
        for (auto* art : {L"\\games\\com.mojang\\development_resource_packs", L"\\games\\com.mojang\\resource_packs"})
            for (auto& p : ordnerIn(n + art)) {
                json::Wert m;
                if (!dateien::jsonLesen(p + L"\\manifest.json", m)) continue;
                const json::Wert* k = m.finde("header");
                const json::Wert* v = k && k->text("uuid") == kPack ? k->finde("version") : nullptr;
                if (v && v->art == json::Wert::Liste) { aus = *v; if (ordner) *ordner = p; return true; }
            }
    return false;
}
bool laden(const std::wstring& p, json::Wert& l) {
    std::string s;
    if (!dateien::gibtEs(p)) { l = json::Wert(); l.art = json::Wert::Liste; return true; }
    return dateien::lesen(p, s) && json::lesen(s, l) && l.art == json::Wert::Liste;
}

// Bilder des Themas an die Stelle kopieren, an der Minecraft sie liest. „aktiv.txt“ kommt zuletzt: fehlt sie, war etwas unvollständig
bool faerben(const std::wstring& pack, const std::string& thema) {
    const std::wstring farben = pack + L"\\farben\\", merker = farben + L"aktiv.txt", von = farben + std::wstring(thema.begin(), thema.end()) + L"\\";
    std::string s;
    if (dateien::lesen(merker, s) && s == thema) return true;
    DeleteFileW(merker.c_str());
    WIN32_FIND_DATAW d;
    HANDLE f = FindFirstFileW((von + L"*.png").c_str(), &d);
    if (f == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    do ok = CopyFileW((von + d.cFileName).c_str(), (pack + L"\\textures\\ui\\" + d.cFileName).c_str(), FALSE) && ok;
    while (FindNextFileW(f, &d));
    FindClose(f);
    return ok && dateien::schreiben(merker, thema);
}

}  // namespace

Stand stand() {
    json::Wert v, l;
    if (!version(v)) return Stand::Fehlt;
    const std::wstring p = liste();
    if (p.empty() || !laden(p, l)) return Stand::Aus;
    for (auto& e : l.liste) if (e.text("pack_id") == kPack) return Stand::An;
    return Stand::Aus;
}
std::string thema() {
    json::Wert v;
    std::wstring o;
    std::string s;
    return version(v, &o) && dateien::lesen(o + L"\\farben\\aktiv.txt", s) ? s : "";
}
// Die laufende Welt hält Minecraft zum Schreiben offen. Beitreten (Server, Realm, Freunde) legt hier nichts an
bool eigeneWelt() {
    for (auto& n : ordnerIn(nutzerOrdner())) for (auto& w : ordnerIn(n + L"\\games\\com.mojang\\minecraftWorlds")) for (auto* art : {L"\\db\\MANIFEST-*", L"\\db\\*.log"}) {
        WIN32_FIND_DATAW d;
        const HANDLE s = FindFirstFileW((w + art).c_str(), &d);
        if (s == INVALID_HANDLE_VALUE) continue;
        bool offen = false;
        do {
            const HANDLE h = CreateFileW((w + L"\\db\\" + d.cFileName).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
            else offen = GetLastError() == ERROR_SHARING_VIOLATION;
        } while (!offen && FindNextFileW(s, &d));
        FindClose(s);
        if (offen) return true;
    }
    return false;
}
std::wstring optionenDatei() { const std::wstring o = kontoOrdner(); return o.empty() ? o : o + L"options.txt"; }
bool schalten(bool an, const std::string& thema, std::string& grund) {
    json::Wert v, l;
    const std::wstring p = liste();
    std::wstring o;
    if (!version(v, &o)) { grund = "Pack is not installed"; return false; }
    if (p.empty() || !laden(p, l)) { grund = "Pack list is not readable"; return false; }
    if (an && !faerben(o, thema)) { grund = "Theme files are not writable"; return false; }
    if (dateien::gibtEs(p)) CopyFileW(p.c_str(), (dateien::datenOrdner() + L"\\global_resource_packs.sicherung.json").c_str(), FALSE);
    std::erase_if(l.liste, [](const json::Wert& e) { return e.text("pack_id") == kPack; });
    if (an) {
        json::Wert e;
        e["pack_id"] = json::Wert(kPack);
        e["version"] = v;
        l.liste.insert(l.liste.begin(), e);
    }
    std::string s;
    json::schreiben(l, s);
    if (dateien::schreiben(p, s + "\n")) return true;
    grund = "Pack list is not writable";
    return false;
}

}  // namespace packs
