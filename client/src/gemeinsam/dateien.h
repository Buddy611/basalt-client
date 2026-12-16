// Dateien, Ordner und Log. Alles unter %APPDATA%\Minecraft Bedrock\javaclient
#pragma once
#include <windows.h>
#include <string>
#include "json.h"

namespace dateien {

inline std::wstring umgebung(const wchar_t* name) {
    wchar_t b[1024];
    DWORD n = GetEnvironmentVariableW(name, b, 1024);
    return n > 0 && n < 1024 ? std::wstring(b, n) : L"";
}

inline std::wstring datenOrdner() {
    std::wstring test = umgebung(L"JAVACLIENT_TESTORDNER");  // nur für test/
    std::wstring o = test;
    if (o.empty()) {
        std::wstring a = umgebung(L"APPDATA");
        if (a.empty()) return L"";
        o = a + L"\\Minecraft Bedrock\\javaclient";
    }
    CreateDirectoryW(o.c_str(), nullptr);
    return o;
}

inline bool gibtEs(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

inline bool lesen(const std::wstring& p, std::string& aus) {
    HANDLE f = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    aus.clear();
    char b[4096]; DWORD n = 0; bool ok = true;
    while ((ok = ReadFile(f, b, sizeof b, &n, nullptr) != 0) && n > 0) {
        aus.append(b, n);
        if (aus.size() > 256u * 1024 * 1024) { ok = false; break; }
    }
    CloseHandle(f);
    return ok;
}

// Erst in eine Nebendatei, dann austauschen: Ein Absturz hinterlässt nie eine halbe Datei.
inline bool schreiben(const std::wstring& p, const std::string& inhalt) {
    const std::wstring neu = p + L".neu";
    HANDLE f = CreateFileW(neu.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0;
    bool ok = WriteFile(f, inhalt.data(), static_cast<DWORD>(inhalt.size()), &n, nullptr) && n == inhalt.size();
    ok = FlushFileBuffers(f) && ok;
    CloseHandle(f);
    return ok && MoveFileExW(neu.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}

inline bool jsonLesen(const std::wstring& p, json::Wert& aus) {
    std::string s;
    return lesen(p, s) && json::lesen(s, aus) && aus.art == json::Wert::Objekt;
}
inline bool jsonSchreiben(const std::wstring& p, const json::Wert& w) {
    std::string s; json::schreiben(w, s); s += "\n";
    return schreiben(p, s);
}

inline void log(const std::wstring& ordner, const std::string& zeile) {
    const std::wstring p = ordner + L"\\log.txt";
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow > 1024 * 1024)
        MoveFileExW(p.c_str(), (ordner + L"\\log-alt.txt").c_str(), MOVEFILE_REPLACE_EXISTING);
    HANDLE f = CreateFileW(p.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME z; GetLocalTime(&z);
    char k[40];
    std::snprintf(k, sizeof k, "%04d-%02d-%02d %02d:%02d:%02d  ", z.wYear, z.wMonth, z.wDay, z.wHour, z.wMinute, z.wSecond);
    const std::string s = k + zeile + "\r\n";
    DWORD n; WriteFile(f, s.data(), static_cast<DWORD>(s.size()), &n, nullptr);
    CloseHandle(f);
}

// Größe + Änderungszeit: reicht, um „neue Fassung“ zu erkennen
inline std::string kennung(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return "fehlt";
    char b[64];
    std::snprintf(b, sizeof b, "%lx%08lx-%lx%08lx", a.nFileSizeHigh, a.nFileSizeLow, a.ftLastWriteTime.dwHighDateTime, a.ftLastWriteTime.dwLowDateTime);
    return b;
}

inline std::wstring modulPfad(HMODULE m) {
    wchar_t b[2048];
    DWORD n = GetModuleFileNameW(m, b, 2048);
    return n > 0 && n < 2048 ? std::wstring(b, n) : L"";
}

}  // namespace dateien
