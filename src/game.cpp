// Everything that the game adds to the kit: which function of ours is asked where. Each entry is explained in the kit's runtime/src/game.h and docs/INTERFACE.md; one that is not filled is left out.
#include "game.h"
#include "gpu.h"
#include "rt.h"
#include "own_settings.h"
#include "own.h"
#include "online.h"
#include "shape.h"
#include "splitscreen.h"
namespace tmx::rt {
void menu_flip(u8* m); void menu_ready(); void rate_ready(); void rate_changed(u32 fps); void shakes_ready(); void ground_ready();                                                     // gamemenu.cpp: "Recomp" in the game's Options
// The sound library tells the owner of a voice what became of it: (voice, owner, what, ...). What 5 says that a piece could not be decoded. That can come when the game has just closed the voice, and then there is no owner: the game looked into it all the same and crashed.
// Rare with a whole disc. With zeros in place of a missing sound file (game.txt, `blank`) every piece of it says so
static Own sound_tells; static void own_sound_tells(Ppu& c, u8* m) { if ((u32)c.r[4]) return sound_tells(c, m); static bool told; if (!told) { told = true; log("the sound library tells nobody %u about voice %u: left out (said once)", (u32)c.r[5], (u32)c.r[3]); } }
[[maybe_unused]] static const bool on = [] {
    // game.in_match = [](u32 port) { return false; };
    quick_ways = QUICK_SPU_REST | QUICK_SPU(3);      // on land a picture waits for SPU 3 alone: it makes the draw commands (18_module_EBCC00), the others mostly look for work (1 January 2027: 15.3 ms a picture, 15.9 without)
    game.standard = mercs2::standard; own_rate = 60; game.code_ready = [] { sound_tells.take(0x6475C0, own_sound_tells); menu_ready(); rate_ready(); shakes_ready(); ground_ready(); shape_ready(); split::ready(); online::ready(); }; game.file = [](const std::string& guest, std::wstring&) { split::file(guest); }; game.rate_changed = rate_changed; no_pointer_in_fullscreen = true; gpu::scene_tone = true;      /* the scene is a picture with floats, one last draw makes 8 bits of it */ game.flip = menu_flip;      // the game draws up to 60 pictures a second by itself and measures their time
    return true;
}();
}
