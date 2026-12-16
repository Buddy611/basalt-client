// Malt jeden Zustand des Installer-Fensters ohne Fenster, Netz und Minecraft: installerbild <ordner> [stufe]
#include "../src/installer/fenster.cpp"

int main(int n, char** a) {
    if (n < 2) return 2;
    g_mal = n > 2 ? atoi(a[2]) : 1;
    g_bewegung = false;
    grundMalen();
    arbeit::Lage neu, alt, da;
    neu.spiel = L"x"; neu.ist = neu.fuer = "1.26.71.1"; neu.neu = "1.0.3";
    alt = da = neu;
    alt.drauf = da.drauf = true; alt.alt = "1.0.2"; da.alt = "1.0.3";
    auto leer = neu, ohne = da, anders = alt, veraltet = da, frisch = neu;
    leer.spiel.clear(); leer.ist.clear();
    ohne.neu.clear(); ohne.fuer.clear(); ohne.netzFehler = "Download from GitHub failed. Are you connected to the internet? (connect 12029)";
    anders.ist = "1.26.80.5"; veraltet.installer = 99; frisch.ist.clear(); frisch.neu.clear(); frisch.spiel.clear();
    const std::string fertig = "Done. Start Minecraft as usual and press Right Shift to open the menu.", laeuft = "Minecraft is still running. Close it completely and try again.",
        rechte = "No access to the Minecraft folder. Close Minecraft, then right-click this installer and choose \"Run as administrator\".";
    const auto I = Tun::Installieren, E = Tun::Entfernen, N = Tun::Nachsehen, O = Tun::Nichts;
    struct Bild { const char* name; Stand s; float x = -1, y = -1; bool unten = false, sicher = false; } bilder[]{
        {"01_sucht", {frisch, N, N}}, {"02_nicht_installiert", {neu, O, N}}, {"03_hover", {neu, O, N}, 360, 330}, {"04_gedrueckt", {neu, O, N}, 360, 330, true},
        {"05_laedt", {neu, I, I, "Downloading...", false, false, .42f}}, {"06_fertig", {da, O, I, fertig, false, true}}, {"07_update", {alt, O, N}}, {"08_aktualisiert", {alt, I, I, "Installing...", false, false, .85f}},
        {"09_aktuell", {da, O, N}}, {"10_rueckfrage", {da, O, N}, 600, 430, false, true}, {"11_entfernt_gerade", {da, E, E, "Removing...", false, false, .2f}}, {"12_entfernt", {neu, O, E, "Basalt Client has been removed. Minecraft is back to normal.", false, true}},
        {"13_minecraft_laeuft", {alt, O, I, laeuft, true}}, {"14_keine_rechte", {da, O, E, rechte, true}}, {"15_kein_internet", {ohne, O, N}}, {"16_kein_minecraft", {leer, O, N}},
        {"17_andere_version", {anders, O, N}}, {"18_alter_installer", {veraltet, O, N}, 681, 35}};
    for (auto& q : bilder) {
        g_stand = q.s; g_mx = q.x; g_my = q.y; g_sicher = q.sicher;
        g_dx = q.unten ? q.x : -1; g_dy = q.unten ? q.y : -1;
        zeichnen(); rechnen();
        std::string p = "P6\n" + std::to_string(kB * g_mal) + " " + std::to_string(kH * g_mal) + "\n255\n";
        for (DWORD f : g_bild) for (int i = 16; i >= 0; i -= 8) p += static_cast<char>(f >> i & 255);
        FILE* d = fopen((std::string(a[1]) + "/" + q.name + ".ppm").c_str(), "wb");
        if (!d) return 1;
        fwrite(p.data(), 1, p.size(), d); fclose(d);
    }
    return 0;
}
