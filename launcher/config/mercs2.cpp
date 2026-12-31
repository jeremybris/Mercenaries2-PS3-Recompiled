// What this game says to the Configuration program (the kit's launcher/config/game.h). Which rows there are: launcher/src/options.cpp
#include "config/game.h"
#include "options.h"
#include "pc_settings.h"
namespace tmx::rt { void log(const char*, ...) {} }                   // what comes from the runtime writes into the game's log; here is none
namespace tmx::config {
static void rows(const std::filesystem::path&) {
    for (auto& o : ui::options()) if (o.page == "Buttons") pc::hide(o.key, [] { return true; });      // this program cannot change them, and the game has no page for them; [buttons] in settings.ini works
    pc::grey("haptics_strength", [] { return std::string(pc::value("haptics") == "off" ? "Haptics are off." : ""); });
    for (const char* k : { "hdr_scene", "hdr_menus", "hdr_peak", "hdr_look", "hdr_black" }) pc::grey(k, [] { return std::string(pc::value("hdr") == "0" ? "HDR is off." : ""); });
    for (const char* k : { "sound_device", "night_mode" }) pc::grey(k, [] { return std::string(pc::value("sound") == "0" ? "Sound is off." : ""); });
}
const Game game = { "Mercenaries 2", L"Mercenaries2PS3.PCPort.Configuration", rows };
}
