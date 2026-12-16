#include "neustart.h"
#include <windows.h>
#include <appmodel.h>
#include <cstring>
#include "../gemeinsam/dateien.h"
#include "packs.h"

namespace neustart {
namespace {

const char g_hier = 0;  // nur um die eigene DLL zu finden
json::Wert g_werte = json::Wert::neuesObjekt();
std::string g_von;

std::string app() {  // so heißt das Spiel im Startmenü
    wchar_t b[512]; UINT32 n = 512;
    return GetCurrentApplicationUserModelId(&n, b) == ERROR_SUCCESS ? utf8(b) : "";
}
bool schreiben(bool oeffnen, std::string& grund) {
    json::Wert w = json::Wert::neuesObjekt();
    w["oeffnen"] = json::Wert(oeffnen);
    w["zeit"] = json::Wert(static_cast<double>(GetTickCount64()));
    w["app"] = json::Wert(app());
    w["datei"] = json::Wert(utf8(packs::optionenDatei()));
    w["werte"] = g_werte;
    w["von"] = json::Wert(g_von);
    if (dateien::jsonSchreiben(auftrag(), w)) return true;
    grund = "Restart file is not writable";
    return false;
}
// Der gestartete Helfer gehört für Windows noch zum Spiel. Er lässt sich deshalb vom Windows-Explorer noch einmal starten (helfer.cpp)
bool helfer(std::string& grund) {
    if (HANDLE da = OpenMutexW(SYNCHRONIZE, FALSE, kWartet)) { CloseHandle(da); return true; }
    HMODULE ich = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&g_hier), &ich);
    std::wstring ordner = dateien::modulPfad(ich);
    ordner.resize(ordner.find_last_of(L'\\') + 1);
    const std::wstring exe = ordner + L"BasaltRestart.exe";
    if (!dateien::gibtEs(exe)) { grund = "BasaltRestart.exe is missing"; dateien::log(dateien::datenOrdner(), "Neustart-Helfer fehlt: BasaltRestart.exe"); return false; }
    const std::wstring zeile = L"\"" + exe + L"\" " + std::to_wstring(GetCurrentProcessId());
    STARTUPINFOW s{}; s.cb = sizeof s;
    PROCESS_INFORMATION p{};
    std::wstring z = zeile;
    const BOOL ok = CreateProcessW(exe.c_str(), z.data(), nullptr, nullptr, FALSE, 0, nullptr, ordner.c_str(), &s, &p);
    const DWORD fehler = ok ? 0 : GetLastError();
    if (!ok) { grund = "Windows error " + std::to_string(fehler); dateien::log(dateien::datenOrdner(), "Neustart-Helfer startet nicht: " + grund); return false; }
    CloseHandle(p.hThread);
    CloseHandle(p.hProcess);
    return true;
}

}  // namespace

json::Wert optionen() {
    std::string s;
    const std::wstring p = packs::optionenDatei();
    return !p.empty() && dateien::lesen(p, s) ? auslesen(s) : json::Wert::neuesObjekt();
}
bool anders(const json::Wert& werte) {
    const json::Wert jetzt = optionen();
    for (auto& [k, v] : werte.objekt) if (const json::Wert* j = jetzt.finde(k); j && j->t != v.t) return true;
    return false;
}
bool vormerken(const json::Wert& werte, const std::string& von, std::string& grund) {
    g_werte = werte; g_von = von;
    if (werte.objekt.empty()) { DeleteFileW(auftrag().c_str()); return true; }  // ein wartender Helfer findet dann nichts mehr zu tun
    return schreiben(false, grund) && helfer(grund);
}
bool aufraeumen(std::string& von) {
    if (!dateien::gibtEs(auftrag())) return false;
    json::Wert w;
    const json::Wert* werte = dateien::jsonLesen(auftrag(), w) ? w.finde("werte") : nullptr;
    const bool offen = werte && !werte->objekt.empty();
    von = w.text("von");
    dateien::log(dateien::datenOrdner(), std::string("Neustart-Helfer hat seinen Auftrag nicht erledigt") + (offen ? ", Minecraft-Einstellungen fehlen noch" : ""));
    DeleteFileW(auftrag().c_str());
    return offen;
}
bool nachtrag(std::string& von, json::Wert& werte) {
    json::Wert w;
    if (!dateien::jsonLesen(nachtragDatei(), w)) return false;
    DeleteFileW(nachtragDatei().c_str());
    const json::Wert* o = w.finde("werte");
    von = w.text("von");
    if (!o || o->objekt.empty() || von.empty()) return false;
    werte = *o;
    return true;
}
bool starten(std::string& grund) { return schreiben(true, grund) && helfer(grund); }

}  // namespace neustart
