// The table of settings of this game: the kit's own, with what is different here. build.py takes this file instead of the kit's launcher/src/options.cpp, for the game, the setup and the Configuration program
#include "src/options.cpp"                                             // the kit's: found by -I kit/launcher, not beside this file
#include "../../src/own_settings.h"
#if !TMX_INPUT_LAYER
#error "this port has the input layer: build with --input-layer"
#endif
namespace tmx::ui {
static void of_this_game() {
    auto& all = options();
    std::erase_if(all, [](const Option& o) { return o.page == "Keys"; });      // this port has no keys of its own yet: the kit's stand for another game's actions. [keys] in user/settings.ini works
    auto drop = [](Option& o, auto which) { std::erase_if(o.values, [&](const Value& v) { return which(v.value); }); };
    for (auto& o : all) {
        if (!o.is_key) if (const char* s = mercs2::standard(o.part.c_str(), o.name.c_str())) { if (*s) o.otherwise = s; else o.ready = false; }      // here too, because the Configuration program does not ask game.standard
        if (o.page == "Buttons") o.help.clear();                      // the kit's words are another game's
        if (o.key == "resolution") o.help = "The size everything is drawn at.";
        if (o.key == "supersampling") { o.help = "Above 100%: finer, smoother edges, costs graphics card time."; drop(o, [](const std::string& v) { return atof(v.c_str()) < 1; }); }      // less changes nothing here: the kit does not know which picture is this game's scene
        if (o.key == "keyboard_player") { o.label = "Keyboard"; o.help = "Off: the game does not listen to the keyboard."; drop(o, [](const std::string& v) { return v != "off" && v != "player 1"; }); for (auto& v : o.values) { v.label = v.value == "off" ? "Off" : "On"; v.tip.clear(); } }      // player 2 plays with a controller
        if (o.key == "frame_rate") { o.help = "The game keeps its normal speed."; drop(o, [](const std::string& v) { return v != "30" && v != "60" && v != "120"; }); for (auto& v : o.values) v.label = v.value + " FPS"; }
        if (o.key == "skip_intro") o.ready = false;                   // nothing in this port reads it
        if (o.key == "haptics") drop(o, [](const std::string& v) { return v == "full"; });      // the same as "vibration" without game.happens
        if (o.key == "mouse" || o.key == "mouse_pace" || o.key == "invert_y") o.ready = false;      // the mouse has no work of its own yet
    }
}
[[maybe_unused]] static const bool changed = [] { of_this_game(); return true; }();      // before main, so before anybody shows, reads or writes a setting
}
