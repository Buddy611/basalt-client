#include "packs.h"
#include <algorithm>
#include "../gemeinsam/packliste.h"

namespace packs {
namespace {

using namespace packliste;  // kPack, nutzerOrdner, ordnerIn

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
bool eigeneWelt(std::wstring* ordner) {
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
        if (offen) { if (ordner) *ordner = w.substr(w.find_last_of(L'\\') + 1); return true; }
    }
    return false;
}
std::wstring optionenDatei() { const std::wstring o = kontoOrdner(); return o.empty() ? o : o + L"options.txt"; }
std::wstring ordner() { json::Wert v; std::wstring o; return version(v, &o) ? o : L""; }
// Nur die beiden Haltungen der Nebenhand in der eigenen Sicht. Die Grundwerte bleiben Minecrafts eigene Variablen, wir ziehen nur die Höhe ab
bool niedrigerSchild(bool an) {
    const std::wstring o = ordner(), p = o + L"\\animations\\basalt_shield.animation.json";
    if (o.empty()) return false;
    if (!an) return !dateien::gibtEs(p) || DeleteFileW(p.c_str());
    const std::string v = "variable.off_hand_first_person_", tiefe = "variable.is_using_bow ? " + v + "with_bow_pos_z : " + v + "pos_z";
    auto liste = [](const std::string& x, const std::string& y, const std::string& z) { return "[\"" + x + "\", \"" + y + "\", \"" + z + "\"]"; };
    const std::string unten = v + "pos_y - 5.0";
    const std::string s = "{\n  \"format_version\": \"1.10.0\",\n  \"animations\": {\n    \"animation.shield.wield_off_hand_first_person\": {\"loop\": true, \"bones\": {\"shield\": {\"position\": " +
        liste(v + "pos_x", unten, tiefe) + ", \"rotation\": " + liste(v + "rot_x", v + "rot_y", v + "rot_z") +
        "}}},\n    \"animation.shield.wield_off_hand_first_person_blocking\": {\"loop\": \"hold_on_last_frame\", \"bones\": {\"shield\": {\"position\": {\"0\": " +
        liste(v + "pos_x + 0.5", unten, tiefe) + ", \"0.1\": " + liste(v + "pos_x + 0.5", unten + " + 3.2", tiefe + " + 1.5") + "}, \"rotation\": " + liste(v + "rot_x", v + "rot_y", v + "rot_z + 10.0") + "}}}\n  }\n}\n";
    CreateDirectoryW((o + L"\\animations").c_str(), nullptr);
    return dateien::schreiben(p, s);
}
// Werte, die Minecraft beim Start aus dem Pack liest. Text und Listen stehen so da, wie sie in die Datei sollen
bool variablen(std::initializer_list<std::pair<const char*, std::string>> werte) {
    json::Wert v;
    std::wstring o;
    std::string s;
    if (!version(v, &o)) return false;
    const std::wstring p = o + L"\\ui\\_global_variables.json";
    if (!dateien::lesen(p, s)) return false;
    const std::string vorher = s;
    for (auto& [name, soll] : werte) {
        const std::string k = std::string("\"") + name + "\": ";
        size_t von = s.find(k);
        if (von == std::string::npos) return false;
        von += k.size();
        size_t bis = s[von] == '[' ? s.find(']', von) : s.find_first_of(",\r\n}", von);
        if (bis == std::string::npos) return false;
        if (s[von] == '[') ++bis;
        s.replace(von, bis - von, soll);
    }
    return s == vorher || dateien::schreiben(p, s);
}
bool loeschfeld(bool ja) { return variablen({{"$basalt_eimer", ja ? "true" : "false"}}); }
// Alle Stufen zeigen. Gesperrte Zeilen sind abgeschaltet, dort erscheinen auch keine Namen beim Zeigen. Deshalb liegt ihr Inhalt
// dort noch einmal außerhalb des Schalters darüber, an genau derselben Stelle. Handeln kann man damit nicht
constexpr char kHandel[] = R"J({
  "namespace": "trade2",
  "tier_stack_panel": { "bindings": [] },
  "trade_toggle_holder": {
    "size": [ "100%", "100%cm - 1px" ],
    "modifications": [
      {
        "array_name": "controls",
        "operation": "insert_back",
        "value": [
          {
            "basalt_namen@trade2.toggle_content_holder": {
              "size": [ "100%", 24 ],
              "anchor_from": "top_middle",
              "anchor_to": "top_middle",
              "layer": 20,
              "bindings": [
                { "binding_type": "collection_details" },
                { "binding_name": "(not #trade_toggle_enabled)", "binding_name_override": "#visible" }
              ]
            }
          }
        ]
      }
    ]
  }
}
)J";
bool handelVorschau(bool ja) {  // eigene Datei statt Variable: so steht bei „aus“ wirklich nichts Eigenes drin
    json::Wert v;
    std::wstring o;
    std::string s;
    if (!version(v, &o)) return false;
    const std::wstring p = o + L"\\ui\\trade_2_screen.json";
    const std::string soll = ja ? kHandel : "{\n  \"namespace\": \"trade2\"\n}\n";
    return (dateien::lesen(p, s) && s == soll) || dateien::schreiben(p, soll);
}
bool ohneKoordinaten(bool ja) { return variablen({{"$basalt_ohne_koordinaten", ja ? "true" : "false"}}); }
bool ohneEffekte(bool ja) { return variablen({{"$basalt_ohne_effekte", ja ? "true" : "false"}}); }
// Minecrafts Faktor für die Chat-Schrift in Hundertsteln: nur bei der glatten Schrift zählt die eingestellte Größe (durch 10), sonst immer 1
int chatFaktor() {
    std::string s;
    if (const std::wstring p = optionenDatei(); p.empty() || !dateien::lesen(p, s)) return 100;
    auto wert = [&](const char* name) { const size_t a = s.starts_with(name) ? 0 : s.find(std::string("\n") + name); return a == std::string::npos ? 0 : std::atoi(s.c_str() + s.find(':', a) + 1); };
    const int groesse = wert("chat_font_size:");
    return wert("chat_typeface:") == 1 && groesse > 0 ? std::clamp(groesse, 1, 100) * 10 : 100;
}
bool chatMasse(int breite, int schrift) {
    std::string s;
    const std::wstring p = ordner() + L"\\ui\\hud_screen.json";
    if (!dateien::lesen(p, s)) return false;
    const std::string vorher = s;
    auto ersetze = [&](size_t ab, const char* von, const char* bis, const std::string& neu) {  // was zwischen den beiden Texten steht
        const size_t a = ab == std::string::npos ? ab : s.find(von, ab), anfang = a == std::string::npos ? a : a + std::strlen(von), e = a == std::string::npos ? a : s.find(bis, anfang);
        if (e == std::string::npos) return false;
        s.replace(anfang, e - anfang, neu);
        return true;
    };
    const int faktor = chatFaktor() * schrift / 10;  // Tausendstel. Eine fertige Zahl: mit einer Rechnung an dieser Stelle zeigt Minecraft den Chat gar nicht
    char mal[16];
    std::snprintf(mal, sizeof mal, "%d.%03d", faktor / 1000, faktor % 1000);
    const std::string b = std::to_string(320 * breite / 100);
    const char* chat = "\"root_panel/chat_stack/chat_panel\"";
    if (!ersetze(0, "\"chat_label\": {", "}", schrift == 100 ? "" : std::string(" \"font_scale_factor\": ") + mal + " ") ||
        !ersetze(s.find(chat), "\"size\": [ ", ",", b) || !ersetze(s.find(chat), "\"max_size\": [ ", ",", b)) return false;
    return s == vorher || dateien::schreiben(p, s);
}
bool meldungenNeben(int prozent) {
    return variablen({{"$basalt_meldung_groesse", "[ \"" + std::to_string(100 - std::abs(prozent)) + "%\", \"100%\" ]"},
                      {"$basalt_meldung_ort", prozent > 0 ? "\"top_left\"" : prozent < 0 ? "\"top_right\"" : "\"top_middle\""}});
}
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
