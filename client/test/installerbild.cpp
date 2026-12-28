// Malt jeden Zustand des Installer-Fensters ohne Fenster, Netz und Minecraft: installerbild <ordner> [stufe] [launcher]
#include "../src/installer/fenster.cpp"

std::wstring fs(const char* p) { return std::wstring(p, p + strlen(p)); }
int main(int n, char** a) {
    if (n < 2) return 2;
    g_mal = n > 2 ? atoi(a[2]) : 1;
    g_bewegung = false;
    g_launcher = n > 3;  // drittes Wort = als Launcher
    if (g_launcher) { g_b = kLaunchB; g_h = kLaunchH; g_name = "Player"; g_skins = skins::lesen(n > 4 ? fs(a[4]) : L""); }
    if (n > 5) for (int i = 0; i < kThemenZahl; ++i) if (std::string(a[5]) == kThemen[i].id) { g_thema = i; g_farbe = kThemen[i].akzent; }
    grundMalen();
    arbeit::Lage neu, alt, da;
    neu.spiel = L"x"; neu.ist = neu.fuer = "1.26.71.1"; neu.neu = "2.0.0";
    alt = da = neu;
    alt.drauf = da.drauf = true; alt.alt = "1.0.13"; da.alt = "2.0.0";
    auto leer = neu, ohne = da, anders = alt, veraltet = da, frisch = neu, aus = da, ohneNeu = neu;
    leer.spiel.clear(); leer.ist.clear();
    aus.an = false; ohneNeu.netzFehler = "Download from GitHub failed. Are you connected to the internet? (connect 12029)"; ohneNeu.neu.clear(); ohneNeu.fuer.clear();
    ohne.neu.clear(); ohne.fuer.clear(); ohne.netzFehler = "Download from GitHub failed. Are you connected to the internet? (connect 12029)";
    anders.ist = "1.26.80.5"; veraltet.installer = 99; frisch.ist.clear(); frisch.neu.clear(); frisch.spiel.clear();
    if (g_launcher) for (auto* q : {&da, &alt, &aus}) q->neues = {{"2.0.0", "2026-12-28", {"#New", "Launcher: play, switch the mod on and off, see what is new and get updates by itself, all in one window", "Own Name: see your name above your head", "#Fixed", "A small thing"}}, {"1.0.13", "2026-12-20", {"Something older", "And more", "Even more", "One more line", "The last line"}}};
    const std::string fertig = "Done. Press Right Shift in the game to open the menu.", laeuft = "Minecraft is still running. Close it completely and try again.",
        rechte = "No access to the Minecraft folder. Close Minecraft, then right-click this launcher and choose \"Run as administrator\".";
    const auto I = Tun::Installieren, E = Tun::Entfernen, N = Tun::Nachsehen, O = Tun::Nichts;
    struct Bild { const char* name; Stand s; float x = -1, y = -1; bool unten = false, sicher = false; } bilder[]{
        {"01_sucht", {frisch, N, N}}, {"02_nicht_installiert", {neu, O, N}}, {"03_hover", {neu, O, N}, 360, 330}, {"04_gedrueckt", {neu, O, N}, 360, 330, true},
        {"05_laedt", {neu, I, I, "Downloading...", false, false, .42f}}, {"06_fertig", {da, O, I, fertig, false, true}}, {"07_update", {alt, O, N}}, {"08_aktualisiert", {alt, I, I, "Installing...", false, false, .85f}},
        {"09_aktuell", {da, O, N}}, {"10_rueckfrage", {da, O, N}, 600, 466, false, true}, {"33_alles_weg", {da, O, N}, -1, -1, false, true}, {"34_letzte_frage", {da, O, N}, -1, -1, false, true}, {"11_entfernt_gerade", {da, E, E, "Removing...", false, false, .2f}}, {"12_entfernt", {neu, O, E, "Basalt Client has been removed. Minecraft is back to normal.", false, true}},
        {"13_minecraft_laeuft", {alt, O, I, laeuft, true}}, {"14_keine_rechte", {da, O, E, rechte, true}}, {"15_kein_internet", {ohne, O, N}}, {"16_kein_minecraft", {leer, O, N}},
        {"17_andere_version", {anders, O, N}}, {"18_alter_installer", {veraltet, O, N}, 681, 35},
        {"19_aus", {aus, O, N}}, {"20_ausgeschaltet", {aus, O, Tun::Aus, "Minecraft now starts without the mod and without Basalt UI. Your settings stay saved.", false, true}, 600, 330}, {"21_angeschaltet", {da, O, Tun::An, "It loads the next time Minecraft starts.", false, true}},
        {"22_startet", {da, O, Tun::Spielen, "Press Right Shift in the game to open the menu.", false, true}}, {"23_spielen_mit_update", {alt, Tun::Spielen, Tun::Spielen, "Downloading...", false, false, .3f}}, {"24_schaltet", {da, Tun::Aus, Tun::Aus, "Starting..."}},
        {"25_schalten_geht_nicht", {da, O, Tun::Aus, laeuft, true}}, {"26_neu_ohne_internet", {ohneNeu, O, N}}, {"27_changelog", {da, O, N}}, {"28_skins", {da, O, N}}, {"29_einstellungen", {da, O, N}}, {"30_profile", {da, O, N}, 300, 330}, {"31_profile_seite", {da, O, N}}, {"32_profile_unten", {da, O, N}}};
    for (auto& q : bilder) {
        g_stand = q.s; g_mx = q.x; g_my = q.y; g_sicher = q.sicher; g_datenWeg = q.name[0] == '3' && q.name[1] >= '3'; g_letzteFrage = std::string(q.name) == "34_letzte_frage"; g_seite = !g_launcher ? 0 : q.name[0] == '2' && q.name[1] >= '7' ? (q.name[1] == '7' ? kNeues : q.name[1] == '8' ? kSkins : kOptionen) : q.sicher ? kOptionen : kSpielen;
        g_dx = q.unten ? q.x : -1; g_dy = q.unten ? q.y : -1;
        g_profilAuf = q.name[0] == '3' && q.name[1] == '0'; g_profile = {"PvP", {"Survival", "PvP", "Building"}, {}};
        for (const char* c : {"{}", R"({"teile":{"minimap":{"an":true},"waypoints":{"an":true},"worldmap":{"an":true},"zoom":{"an":false}},"aussehen":{"thema":"forest","feuer":true}})", R"({"teile":{"armor":{"an":true},"effects":{"an":true},"togglekeys":{"an":true},"crosshair":{"an":true}},"aussehen":{"thema":"crimson","feuer":true,"schild":true}})", R"({"serverSicher":true,"aussehen":{"thema":"ocean"}})"}) { g_profile.inhalt.push_back({{}, true, true}); json::lesen(c, g_profile.inhalt.back().client); }
        if (q.name[0] == '3' && q.name[1] > '0' && !q.sicher) { g_seite = kProfile; g_profilWahl = q.name[1] == '1' ? 2 : 1; g_rollenMax = 9999; g_rollen = q.name[1] == '1' ? 0.f : 9999.f; } else g_rollen = 0;
        if (q.name[0] == '3') zeichnen();  // erst danach ist die Höhe der Liste bekannt
        zeichnen(); rechnen();
        std::string p = "P6\n" + std::to_string(g_b * g_mal) + " " + std::to_string(g_h * g_mal) + "\n255\n";
        for (DWORD f : g_bild) for (int i = 16; i >= 0; i -= 8) p += static_cast<char>(f >> i & 255);
        FILE* d = fopen((std::string(a[1]) + "/" + q.name + ".ppm").c_str(), "wb");
        if (!d) return 1;
        fwrite(p.data(), 1, p.size(), d); fclose(d);
    }
    return 0;
}
