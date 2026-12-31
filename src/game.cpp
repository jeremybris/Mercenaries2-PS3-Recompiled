// Everything that the game adds to the kit: which function of ours is asked where. Each entry is explained in the kit's runtime/src/game.h and docs/INTERFACE.md; one that is not filled is left out.
#include "game.h"
#include "gpu.h"
#include "rt.h"
#include "own_settings.h"
#include "online.h"
#include "shape.h"
#include "splitscreen.h"
namespace tmx::rt {
void menu_flip(u8* m); void menu_ready(); void rate_ready(); void rate_changed(u32 fps); void shakes_ready();                                                     // gamemenu.cpp: "Recomp" in the game's Options
[[maybe_unused]] static const bool on = [] {
    // game.in_match = [](u32 port) { return false; };
    game.standard = mercs2::standard; own_rate = 60; game.code_ready = [] { menu_ready(); rate_ready(); shakes_ready(); shape_ready(); split::ready(); online::ready(); }; game.file = [](const std::string& guest, std::wstring&) { split::file(guest); }; game.rate_changed = rate_changed; no_pointer_in_fullscreen = true; gpu::scene_tone = true;      /* the scene is a picture with floats, one last draw makes 8 bits of it */ game.flip = menu_flip;      // the game draws up to 60 pictures a second by itself and measures their time
    return true;
}();
}
