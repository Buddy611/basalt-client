// Ersatz fürs Spiel: lädt wtsapi32.dll genauso (Import), benutzt die zwei Funktionen und läuft n Millisekunden.
#include <windows.h>
#include <cstdlib>
#include <cwchar>
extern "C" __declspec(dllimport) BOOL WINAPI WTSRegisterSessionNotification(HWND, DWORD);
extern "C" __declspec(dllimport) BOOL WINAPI WTSUnRegisterSessionNotification(HWND);

int wmain(int n, wchar_t** a) {
    HWND w = CreateWindowExW(0, L"STATIC", L"probe", 0, 0, 0, 10, 10, nullptr, nullptr, nullptr, nullptr);
    if (!WTSRegisterSessionNotification(w, 0)) return 10;  // Weiterleitung kaputt
    if (!WTSUnRegisterSessionNotification(w)) return 11;
    Sleep(n > 1 ? _wtoi(a[1]) : 3000);
    const wchar_t* art = n > 2 ? a[2] : L"normal";
    if (wcscmp(art, L"crash") == 0) { SetErrorMode(SEM_NOGPFAULTERRORBOX); *reinterpret_cast<volatile int*>(8) = 1; }
    if (wcscmp(art, L"hart") == 0) TerminateProcess(GetCurrentProcess(), 1);
    return 0;
}
