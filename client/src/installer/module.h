// Namen und Zeichen der Module für die Seite „Profiles“ im Launcher. Muss zu g_module in menue.cpp passen, teilen/bauen.py prüft das
#pragma once
#include "../client/erzeugt/atlas.h"

struct ModulName { const char *id, *name; const atlas::Bild* bild; bool standard; };  // standard = an, wenn im Profil nichts dazu steht
constexpr ModulName kModule[]{
    {"fps", "FPS", &atlas::fps_klein, true},
    {"cps", "CPS", &atlas::cps_klein, true},
    {"keystrokes", "Keystrokes", &atlas::keys_klein, true},
    {"coordinates", "Coordinates", &atlas::pos_klein, true},
    {"zoom", "Zoom", &atlas::zoom_klein, true},
    {"fullbright", "Fullbright", &atlas::licht_klein, false},
    {"clock", "Clock", &atlas::uhr_klein, false},
    {"crosshair", "Crosshair", &atlas::kreuz_klein, false},
    {"armor", "Armor", &atlas::panzer_klein, false},
    {"itemcounter", "Item Counter", &atlas::kiste_klein, false},
    {"effects", "Effects", &atlas::trank_klein, false},
    {"waypoints", "Waypoints", &atlas::fahne_klein, false},
    {"minimap", "Minimap", &atlas::karte_klein, false},
    {"freelook", "Freelook", &atlas::frei_klein, false},
    {"f3", "F3 Screen", &atlas::f3_klein, false},
    {"playerlist", "Player List", &atlas::liste_klein, false},
    {"outline", "Block Outline", &atlas::rahmen_klein, false},
    {"shulker", "Shulker Preview", &atlas::shulker_klein, false},
    {"freecam", "Freecam", &atlas::flug_klein, false},
    {"chunks", "Chunk Borders", &atlas::chunk_klein, false},
    {"hitboxes", "Hitboxes", &atlas::kasten_klein, false},
    {"vsync", "Disable VSync", &atlas::vsync_klein, false},
    {"food", "Food", &atlas::keule_klein, false},
    {"worldmap", "World Map", &atlas::globus_klein, false},
    {"notes", "Notes", &atlas::notiz_klein, false},
    {"mousetweaks", "Mouse Tweaks", &atlas::zieher_klein, false},
    {"trades", "Locked Trades", &atlas::handel_klein, false},
    {"durability", "Item Durability", &atlas::panzer_klein, false},
    {"ownname", "Own Name", &atlas::namen_klein, false},
    {"health", "Health Indicator", &atlas::herz_klein, false},
    {"togglekeys", "Toggle Keys", &atlas::rennen_klein, false},
    {"quickleave", "Quick Leave", &atlas::raus_klein, false},
    {"calculator", "Calculator", &atlas::rechner_klein, false},
    {"infobox", "Info Box", &atlas::info_klein, false},
    {"chat", "Chat", &atlas::chat_klein, false},
};
// Schalter der Seite „Client“, stehen im Profil unter „aussehen“ und wirken nur mit Basalt UI
constexpr ModulName kPackSchalter[]{
    {"feuer", "Low Fire", &atlas::flamme_klein, false}, {"schild", "Low Shield", &atlas::abwehr_klein, false}, {"wasser", "Clear Water", &atlas::tropfen_klein, false},
    {"lava", "Clear Lava", &atlas::lava_klein, false}, {"handel", "Trade Preview", &atlas::handel_klein, false}, {"eimer", "Trash Slot", &atlas::eimer_klein, false},
};
