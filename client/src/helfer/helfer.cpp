// BasaltRestart.exe <Prozessnummer>: wartet, bis Minecraft zu ist, trägt die Einstellungen eines Profils ein und öffnet Minecraft wieder.
// Gestartet von der Mod (neustart.cpp). Rührt Minecraft selbst nicht an, läuft nie dauerhaft und nicht beim Windows-Start.
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <exdisp.h>
#include <wrl/client.h>
#include <objbase.h>
#include <appmodel.h>
#include <tlhelp32.h>
#include <cwchar>
#include "../gemeinsam/optionen.h"

using Microsoft::WRL::ComPtr;

constexpr ULONGLONG kZuSpaet = 3 * 60 * 1000;  // schließt Minecraft erst viel später, wird es nicht mehr überraschend geöffnet

constexpr DWORD kRest = 45 * 1000;              // so lange darf Windows brauchen, bis vom alten Spiel nichts mehr läuft

bool inHuelle() { UINT32 n = 0; return GetCurrentPackageFullName(&n, nullptr) != APPMODEL_ERROR_NO_PACKAGE; }
// Solange irgendein Programm in der App-Hülle des Spiels läuft, meldet Windows beim Öffnen „Dieses Spiel wird bereits ausgeführt“ (0x800705b4).
// Vom Spiel gestartet steckt auch der Helfer darin. Die Windows-Optionen zum Lösen (DESKTOP_APP_BREAKAWAY) wirken hier nicht (im Spiel geprüft),
// deshalb startet ihn der Windows-Explorer noch einmal, dann gehört er nicht mehr zum Spiel.
bool nachDraussen(const std::wstring& pid) {
    // Im Spiel heißt der Ordner „WindowsApps“, außerhalb darf man nur über den echten Pfad starten
    wchar_t ich[1024], echt[1024];
    if (const DWORD n = GetModuleFileNameW(nullptr, ich, 1024); !n || n >= 1024) return false;
    const HANDLE f = CreateFileW(ich, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    const DWORD n = GetFinalPathNameByHandleW(f, echt, 1024, FILE_NAME_NORMALIZED);
    CloseHandle(f);
    if (!n || n >= 1024) return false;
    const std::wstring exe = wcsncmp(echt, L"\\\\?\\", 4) ? echt : echt + 4;
    ComPtr<IShellWindows> fenster; ComPtr<IDispatch> tisch, flaeche, anwendung; ComPtr<IServiceProvider> dienst;
    ComPtr<IShellBrowser> browser; ComPtr<IShellView> ansicht; ComPtr<IShellFolderViewDual> ordner; ComPtr<IShellDispatch2> shell;
    VARIANT wo{}, leer{}, text{}; long h = 0;
    wo.vt = VT_I4; wo.lVal = CSIDL_DESKTOP;
    if (FAILED(CoCreateInstance(CLSID_ShellWindows, nullptr, CLSCTX_LOCAL_SERVER, IID_PPV_ARGS(&fenster))) ||
        fenster->FindWindowSW(&wo, &leer, SWC_DESKTOP, &h, SWFO_NEEDDISPATCH, &tisch) != S_OK || FAILED(tisch.As(&dienst)) ||
        FAILED(dienst->QueryService(SID_STopLevelBrowser, IID_PPV_ARGS(&browser))) || FAILED(browser->QueryActiveShellView(&ansicht)) ||
        FAILED(ansicht->GetItemObject(SVGIO_BACKGROUND, IID_PPV_ARGS(&flaeche))) || FAILED(flaeche.As(&ordner)) ||
        FAILED(ordner->get_Application(&anwendung)) || FAILED(anwendung.As(&shell))) return false;
    const BSTR datei = SysAllocString(exe.c_str());
    text.vt = VT_BSTR; text.bstrVal = SysAllocString((pid + L" draussen").c_str());
    const HRESULT r = shell->ShellExecute(datei, text, leer, leer, leer);
    SysFreeString(datei); SysFreeString(text.bstrVal);
    if (FAILED(r)) return false;
    for (int i = 0; i < 40; ++i) {  // erst gehen, wenn der andere wirklich wartet
        if (HANDLE da = OpenMutexW(SYNCHRONIZE, FALSE, neustart::kWartet)) { CloseHandle(da); return true; }
        Sleep(100);
    }
    return false;
}
// Programme, die noch zum Spiel gehören (ohne den Helfer selbst), z. B. „gamelaunchhelper.exe“
std::string reste(const std::wstring& familie) {
    std::string namen;
    HANDLE h = familie.empty() ? INVALID_HANDLE_VALUE : CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (h == INVALID_HANDLE_VALUE) return namen;
    PROCESSENTRY32W e{}; e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW(h, &e); ok; ok = Process32NextW(h, &e)) {
        if (e.th32ProcessID == GetCurrentProcessId()) continue;
        HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID);
        if (!p) continue;
        wchar_t f[PACKAGE_FAMILY_NAME_MAX_LENGTH + 1]; UINT32 n = PACKAGE_FAMILY_NAME_MAX_LENGTH + 1;
        if (GetPackageFamilyName(p, &n, f) == ERROR_SUCCESS && !_wcsicmp(f, familie.c_str())) namen += (namen.empty() ? "" : ", ") + neustart::utf8(e.szExeFile);
        CloseHandle(p);
    }
    CloseHandle(h);
    return namen;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR text, int) {
    using namespace neustart;
    const std::wstring ordner = dateien::datenOrdner();
    const unsigned long pid = wcstoul(text, nullptr, 10);
    (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (!wcsstr(text, L"draussen") && inHuelle()) {
        if (nachDraussen(std::to_wstring(pid))) return 0;
        dateien::log(ordner, "Neustart-Helfer: der Windows-Explorer hat ihn nicht gestartet, er bleibt in der Hülle des Spiels");
    }
    const HANDLE wartet = CreateMutexW(nullptr, FALSE, kWartet);
    if (wartet && GetLastError() == ERROR_ALREADY_EXISTS) return 0;  // ein anderer Helfer wartet schon, er liest den neuesten Auftrag
    if (HANDLE spiel = OpenProcess(SYNCHRONIZE, FALSE, pid)) { WaitForSingleObject(spiel, INFINITE); CloseHandle(spiel); }
    if (wartet) CloseHandle(wartet);
    json::Wert w;
    if (!dateien::jsonLesen(auftrag(), w)) return 0;
    const json::Wert* werte = w.finde("werte");
    const std::wstring datei = breit(w.text("datei"));
    std::string s;
    bool erledigt = true;
    if (werte && !werte->objekt.empty()) {
        Sleep(1000);  // Windows gibt die Datei manchmal erst kurz nach dem Ende frei
        int n = 0;
        const bool ok = dateien::lesen(datei, s) && s.size() > 20;
        if (const std::string von = w.text("von"); ok && !von.empty()) {  // letzter Stand fürs bisherige Profil
            json::Wert n2 = json::Wert::neuesObjekt();
            n2["von"] = json::Wert(von); n2["werte"] = auslesen(s);
            dateien::jsonSchreiben(nachtragDatei(), n2);
        }
        const std::string neu = ok ? eintragen(s, *werte, n) : "";
        erledigt = ok && (!n || (dateien::schreiben(ordner + L"\\options.sicherung.txt", s) && dateien::schreiben(datei, neu)));
        dateien::log(ordner, erledigt ? "Neustart-Helfer: " + std::to_string(n) + " Minecraft-Einstellungen eingetragen" : "Neustart-Helfer: options.txt nicht lesbar oder nicht schreibbar, nichts geändert");
    }
    if (erledigt) DeleteFileW(auftrag().c_str());  // sonst bleibt er liegen, die Mod versucht es beim nächsten Start neu
    const json::Wert* zeit = w.finde("zeit");
    if (!w.wahr("oeffnen") || !zeit || static_cast<double>(GetTickCount64()) - zeit->z > static_cast<double>(kZuSpaet)) return 0;
    const std::string name = w.text("app");
    const std::wstring ziel = name.empty() ? L"minecraft:" : L"shell:AppsFolder\\" + breit(name);
    if (!dateien::umgebung(L"JAVACLIENT_TESTORDNER").empty()) { dateien::log(ordner, "Neustart-Helfer: würde jetzt öffnen " + utf8(ziel)); return 0; }
    const std::wstring familie = breit(name.substr(0, name.find('!')));
    const ULONGLONG ab = GetTickCount64();
    std::string rest = reste(familie), gesehen = rest;
    while (!rest.empty() && GetTickCount64() - ab < kRest) { Sleep(250); rest = reste(familie); }
    dateien::log(ordner, std::string("Neustart-Helfer: ") + (inHuelle() ? "noch in der Hülle des Spiels" : "außerhalb der Hülle des Spiels") + ", altes Spiel weg nach " + std::to_string(GetTickCount64() - ab) + " ms" + (gesehen.empty() ? "" : " (lief noch: " + gesehen + ")"));
    if (!rest.empty()) { dateien::log(ordner, "Neustart-Helfer: es läuft noch " + rest + ", Minecraft nicht geöffnet"); return 0; }
    Sleep(2500);  // Windows räumt die Hülle erst kurz danach weg
    const auto r = reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", ziel.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
    dateien::log(ordner, r > 32 ? "Neustart-Helfer: Minecraft wieder geöffnet" : "Neustart-Helfer: Minecraft ließ sich nicht öffnen, Fehler " + std::to_string(r));
    Sleep(3000);
    return 0;
}
