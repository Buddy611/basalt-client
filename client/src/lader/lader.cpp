// Lader: liegt als wtsapi32.dll im Spielordner. Alle echten Funktionen gehen per Weiterleitung
// (siehe erzeugte weiterleitung.def) an das Original in System32. Nebenbei lädt er javaclient\client.dll.
#include "../gemeinsam/absturzschutz.h"
#include "../gemeinsam/packliste.h"
#include "../gemeinsam/schnittstelle.h"

namespace {

HMODULE g_selbst;

bool umschaltGehalten() {  // kurz beobachten, damit auch spätes Drücken zählt
    if (GetEnvironmentVariableW(L"JAVACLIENT_TESTORDNER", nullptr, 0)) return GetEnvironmentVariableW(L"PROBE_UMSCHALT", nullptr, 0) > 0;  // im Test tippt man vielleicht nebenbei
    for (int i = 0; i < 30; ++i) {
        if (GetAsyncKeyState(VK_SHIFT) & 0x8000) return true;
        Sleep(50);
    }
    return false;
}

int startenGeschuetzt(ClientStartFn f, const StartInfo* i) {
    __try { return f(i); } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}

void arbeiten() {
    const std::wstring ordner = dateien::datenOrdner();
    if (ordner.empty()) return;
    packliste::pruefen(ordner);  // zuerst: gleich liest Minecraft die Liste
    schutz::Absturzschutz s(ordner);

    const bool ohne = umschaltGehalten();
    packliste::ohneClient(ordner, ohne);
    if (ohne) {
        s.aus();
        dateien::log(ordner, "Lader: Umschalt gehalten, Minecraft startet ohne Client");
        return;
    }
    const std::wstring ich = dateien::modulPfad(g_selbst);
    const std::wstring dll = ich.substr(0, ich.find_last_of(L'\\')) + L"\\javaclient\\client.dll";
    if (!dateien::gibtEs(dll)) {
        dateien::log(ordner, "Lader: javaclient\\client.dll fehlt, Minecraft startet ohne Client");
        return;
    }
    const auto stufe = s.beginnen(dateien::kennung(dateien::modulPfad(nullptr)) + "|" + dateien::kennung(dll));
    if (!s.meldung.empty()) dateien::log(ordner, "Lader: " + s.meldung);
    dateien::log(ordner, std::string("Lader: Start, Stufe ") + schutz::name(stufe));
    if (stufe == schutz::Stufe::OhneClient) return;

    HMODULE m = LoadLibraryW(dll.c_str());
    if (!m) {
        const DWORD fehler = GetLastError();
        s.aus();
        dateien::log(ordner, "Lader: client.dll lässt sich nicht laden, Fehler " + std::to_string(fehler));
        return;
    }
    auto f = reinterpret_cast<ClientStartFn>(GetProcAddress(m, "ClientStart"));
    const StartInfo info{sizeof(StartInfo), ordner.c_str(), stufe == schutz::Stufe::NurKern};
    const int r = f ? startenGeschuetzt(f, &info) : -2;
    if (r != 0) {
        s.aus();
        dateien::log(ordner, "Lader: Client meldet Fehler " + std::to_string(r) + ", Minecraft läuft ohne ihn weiter");
    }
}

DWORD WINAPI faden(void*) {
    try { arbeiten(); } catch (...) {}
    return 0;
}

bool istMinecraft() {
    const std::wstring p = dateien::modulPfad(nullptr);
    const std::wstring n = p.substr(p.find_last_of(L'\\') + 1);
    return _wcsicmp(n.c_str(), L"Minecraft.Windows.exe") == 0 || _wcsicmp(n.c_str(), L"probespiel.exe") == 0 || _wcsicmp(n.c_str(), L"probebild.exe") == 0;
}

}  // namespace

BOOL WINAPI DllMain(HINSTANCE h, DWORD grund, void*) {
    if (grund == DLL_PROCESS_ATTACH) {
        g_selbst = h;
        DisableThreadLibraryCalls(h);
        if (istMinecraft())
            if (HANDLE t = CreateThread(nullptr, 0, faden, nullptr, 0, nullptr)) CloseHandle(t);
    }
    return TRUE;
}
