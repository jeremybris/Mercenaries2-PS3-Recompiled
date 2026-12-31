// The standard values of this game's settings, and the rows of the kit that do nothing here. The menus of the launcher (launcher/src/options.cpp) and user/settings.ini both follow this list
#pragma once
#include <cstring>
#include <string>
namespace tmx::mercs2 {
// "": this game has no such thing, the row is hidden and not written. nullptr: as the kit has it
inline const char* standard(const char* part, const char* name) {
    const std::string row = std::string(part) + "/" + name;
    static const char* const own[][2] = { { "picture/fps", "60" },      // the game runs at up to 60 by itself
        { "picture/fullscreen", "1" } };      // the whole screen without a frame (asked for by the person the port is for)
    for (auto& x : own) if (row == x[0]) return x[1];
    static const char* const gone[] = {
        "picture/aspect", "picture/fov", "picture/detail", "picture/hud", "picture/camera", "picture/draw_distance", "picture/effects", "picture/edges", "picture/motion_blur", "picture/glow", "picture/distance_blur", "picture/dlss_preset",      // nothing in this port reads them
        "picture/even_pace",                                          // needs a word from the game at the start of each picture
        "sound/loops", "sound/reserve", "controls/pictures", "controls/adaptive_triggers", "controls/motion", "controls/stick_response",
        "game/pause_background" };                                    // the port cannot tell play from a film yet
    for (const char* x : { "picture/colour_", "picture/upscaling" }) if (row.starts_with(x)) return "";      // need a marked 3D scene
    for (const char* x : gone) if (row == x) return ""; return nullptr;
}
}
