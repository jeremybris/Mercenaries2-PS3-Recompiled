// The mouse pointer: a plain slim arrow of signal orange, dark at the rim, that turns white at the tip while a button is held. Drawn from code. The kit's launcher/overlay/cursor.h takes it when it lies in launcher/look
#pragma once
#include <rex/ui/menu_cursor.h>
namespace tmx::ui {
inline rex::ui::MenuCursorStyle make_menu_cursor() {
    using Layer = rex::ui::MenuCursorLayer; using Colour = rex::ui::MenuCursorColor; using Points = std::vector<std::array<float, 2>>;
    const Points whole = { { 0, 0 }, { 0, 0.86f }, { 0.24f, 0.63f }, { 0.60f, 0.60f } }, light = { { 0.03f, 0.08f }, { 0.03f, 0.76f }, { 0.20f, 0.59f } }, tip = { { 0, 0 }, { 0, 0.22f }, { 0.155f, 0.155f } };
    const Colour night = { 17, 18, 15, 255 }, shade = { 0, 0, 0, 150 };
    auto make = [&](Colour rim, Colour top, Colour low, Colour lit_top, Colour lit_low, Colour tip_colour, float glow) {
        return std::vector<Layer>{ { whole, 0.03f, glow, 0.02f, 0.025f, shade, shade }, { whole, 0.046f, 0, 0, 0, night, night }, { whole, 0.022f, 0, 0, 0, rim, rim }, { whole, -0.004f, 0, 0, 0, top, low }, { light, 0, 0, 0, 0, lit_top, lit_low }, { tip, -0.008f, 0, 0, 0, tip_colour, tip_colour } }; };
    rex::ui::MenuCursorStyle s; s.normal = make({ 250, 238, 210, 255 }, { 188, 102, 52, 255 }, { 121, 62, 29, 255 }, { 255, 193, 157, 255 }, { 225, 120, 60, 255 }, { 255, 193, 157, 255 }, 0.10f);
    s.pressed = make({ 255, 250, 238, 255 }, { 225, 120, 60, 255 }, { 161, 85, 41, 255 }, { 255, 240, 206, 255 }, { 251, 151, 92, 255 }, { 255, 255, 255, 255 }, 0.14f); return s;
}
}
