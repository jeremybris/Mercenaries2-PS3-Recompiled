// The kit's system tests are linked without the settings menu, which needs the launcher's settings (tests/system/left_out.txt): what the rest of the game's own code asks of it
#include "test.h"
namespace tmx::rt { void menu_flip(u8*) {} void menu_ready() {} }
#include <string_view>
namespace tmx::pc { std::string value(std::string_view) { return {}; } }      // src/splitscreen.cpp hands player 1's settings on
