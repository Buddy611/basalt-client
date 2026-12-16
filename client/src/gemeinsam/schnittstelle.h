// Was der Lader der client.dll beim Start mitgibt.
#pragma once
struct StartInfo {
    unsigned groesse;          // sizeof(StartInfo)
    const wchar_t* ordner;     // Datenordner
    int nurKern;               // 1 = nach zwei Abstürzen: keine Module laden
};
using ClientStartFn = int(__cdecl*)(const StartInfo*);
