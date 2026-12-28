// Was sich die Mod und der Neustart-Helfer teilen: der Auftrag und das Eintragen in Minecrafts options.txt.
#pragma once
#include <windows.h>
#include <string>
#include "dateien.h"
#include "json.h"

namespace neustart {

inline std::wstring auftrag(const std::wstring& ort = dateien::datenOrdner()) { return ort + L"\\neustart.json"; }
constexpr wchar_t kWartet[] = L"Local\\BasaltRestartWartet";  // gibt es, solange ein Helfer auf das Spielende wartet
inline std::wstring nachtragDatei(const std::wstring& ort = dateien::datenOrdner()) { return ort + L"\\nachtrag.json"; }
inline std::string utf8(const std::wstring& w) {
    std::string s(static_cast<size_t>(WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), s.data(), static_cast<int>(s.size()), nullptr, nullptr);
    return s;
}
inline std::wstring breit(const std::string& s) {
    std::wstring w(static_cast<size_t>(MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0)), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), static_cast<int>(w.size()));
    return w;
}

// Nur was man in Minecrafts Einstellungen selbst verstellt. Konto, Käufe, Server, Entwickler- und Geräte-Einträge bleiben immer außen vor.
inline bool erlaubt(const std::string& k) {
    for (auto* a : {"gfx_debug", "gfx_has_set", "gfx_multithreaded", "gfx_safe_zone", "gfx_splitscreen", "ctrl_resetOnStart"}) if (k.starts_with(a)) return false;
    for (auto* a : {"keyboard_type_", "ctrl_", "gfx_", "audio_", "chat_color", "chat_font", "chat_line", "chat_mentions", "chat_typeface", "subtitle_", "command_macro_command_"}) if (k.starts_with(a)) return true;
    for (auto* g : {"game_thirdperson", "camera_shake", "hide_endflash", "screen_animations", "panorama_scroll_speed", "darkness_effect_modifier", "screen_distortion",
                    "glint_strength", "glint_speed", "enable_gameplay_subtitles", "hide_own_gameplay_subtitles", "hide_ambient_gameplay_subtitles", "shadow_quality", "cloud_quality",
                    "block_light_quality", "volumetric_fog_quality", "reflections_quality", "bloom_strength", "bloom_custom_strength", "show_control_tips", "chat_message_duration", "toast_notification_duration"})
        if (k == g) return true;
    return false;
}
// Nummer des Kontos aus ...\Users\<Nummer>\games\com.mojang\minecraftpe\options.txt
inline std::string konto(const std::wstring& optionen) {
    const size_t e = optionen.rfind(L"\\games\\com.mojang\\"), a = e == std::wstring::npos || !e ? e : optionen.rfind(L'\\', e - 1);
    return a == std::wstring::npos ? "" : utf8(optionen.substr(a + 1, e - a - 1));
}
// Ruft f(Name, Anfang und Länge des Werts) für jede Zeile auf
template <class F> void zeilen(const std::string& s, F&& f) {
    for (size_t i = 0; i < s.size();) {
        size_t e = s.find('\n', i);
        if (e == std::string::npos) e = s.size();
        size_t ende = e;
        if (ende > i && s[ende - 1] == '\r') --ende;
        const size_t d = s.find(':', i);
        if (d != std::string::npos && d < ende) f(s.substr(i, d - i), d + 1, ende - d - 1);
        i = e + 1;
    }
}

inline json::Wert auslesen(const std::string& datei) {  // alle erlaubten Einträge
    json::Wert w = json::Wert::neuesObjekt();
    zeilen(datei, [&](const std::string& k, size_t a, size_t n) { if (erlaubt(k)) w[k] = json::Wert(datei.substr(a, n)); });
    return w;
}
// Ersetzt nur Zeilen, die es schon gibt und die erlaubt sind
inline std::string eintragen(const std::string& s, const json::Wert& werte, int& geaendert) {
    std::string neu;
    size_t bis = 0;
    geaendert = 0;
    zeilen(s, [&](const std::string& k, size_t a, size_t n) {
        const json::Wert* w = werte.finde(k);
        if (!w || w->art != json::Wert::Text || !erlaubt(k) || w->t.find_first_of("\r\n") != std::string::npos || s.compare(a, n, w->t) == 0) return;
        neu.append(s, bis, a - bis).append(w->t);
        bis = a + n;
        ++geaendert;
    });
    return neu.append(s, bis);
}

}  // namespace neustart
