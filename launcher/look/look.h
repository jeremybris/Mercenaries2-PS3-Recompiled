// The look of this port's own windows (Configuration program, setup, progress screen, performance display): a supply crate in the field. Dark olive plates with two cut corners, signal orange for what is chosen,
// the stripes of a barrier along the lower edge. Everything is made from polygons in this file; nothing of the game is in it and nothing imitates it.
// Taken by launcher/overlay/style.h of the kit when it lies in launcher/look. Colours: 0xRRGGBBAA
#pragma once
#include <rex/ui/overlay/pause_menu_style.h>
#include <rex/ui/overlay/perf_overlay.h>
#include <overlay/setup_look.h>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <vector>
#define TMX_LOOK_SETUP                                               // make_setup_look: src/skin.cpp
#define LOOK_PANEL                                                   // panel_ink: overlay/panel.cpp
namespace tmx::ui {
// ---- building stones
// A plate like a tag on a crate: two opposite corners cut off, the others square; `out`: larger than the part by this much
inline std::vector<rex::ui::pause_menu::Point> plate(float out, float cut) {
    using namespace rex::ui::pause_menu; cut *= 1.8f;
    return { { Near(cut - out), Near(-out) }, { Far(out), Near(-out) }, { Far(out), Far(out - cut) }, { Far(out - cut), Far(out) }, { Near(-out), Far(out) }, { Near(-out), Near(cut - out) } };
}
// Corners in parts of the window, for what lies behind everything
inline std::vector<rex::ui::pause_menu::Point> band(std::initializer_list<std::array<float, 2>> v) { std::vector<rex::ui::pause_menu::Point> p; for (auto& a : v) p.push_back({ { a[0], 0, true }, { a[1], 0, true } }); return p; }
inline rex::ui::pause_menu::Shapes join(std::vector<rex::ui::pause_menu::Shapes> v) { rex::ui::pause_menu::Shapes s; for (auto& x : v) s.insert(s.end(), x.begin(), x.end()); return s; }
// The marking of a barrier along the lower edge: slanted stripes that fade upwards, and a pale field behind them
inline rex::ui::pause_menu::Shapes stripes() {
    using namespace rex::ui::pause_menu; Shapes s{ Polygon(band({ { 0.0f, 0.62f }, { 1.0f, 0.44f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } }), Down(0x3A402A50, 0x1B1E1430)) };
    for (int i = 0; i < 9; i++) { const float x = 0.02f + 0.115f * i; s.push_back(Polygon(band({ { x + 0.035f, 0.955f }, { x + 0.085f, 0.955f }, { x + 0.05f, 1.0f }, { x, 1.0f } }), Down(0xD9641C50, 0xD9641C90))); }
    return s;
}
// ---- plates
// The large plate things stand on: a soft shadow, a orange hairline, olive with a lighter upper edge
inline rex::ui::pause_menu::Shapes panel(float out) {
    using namespace rex::ui::pause_menu;
    return Shapes{ Polygon(plate(out + 7, 16), Flat(0x00000070)), Polygon(plate(out, 12), Down(0xBC6634FF, 0x3B432DFF)), Polygon(plate(out - 1.5f, 11), Down(0x252820F8, 0x151712FA)), Fill({ Near(12 - out), Near(3 - out), Far(out - 12), Near(4.5f - out) }, Across(0xFDBF9B40, 0xFDBF9B00)) };
}
// What is chosen: a bar of plain orange. Dark letters stand on it
inline rex::ui::pause_menu::Shapes bright(float out) {
    using namespace rex::ui::pause_menu;
    return Shapes{ Polygon(plate(out + 4, 8), Flat(0x00000070)), Polygon(plate(out, 6), Down(0xFFB88FFF, 0xDC6E2EFF)), Fill({ Near(-out), Near(6 - out), Near(5 - out), Far(out - 6) }, Flat(0xFFFFFFFF)) };
}
// The same quieter, for rows with values: lit olive with a orange edge. Light letters stand on it
inline rex::ui::pause_menu::Shapes marked(float out) {
    using namespace rex::ui::pause_menu;
    return Shapes{ Fill(Inset(-out), Across(0x454B3BFF, 0x2B2E25FF)), Fill({ Near(-out), Near(-out), Near(5 - out), Far(out) }, Flat(0xF9782EFF)) };
}
inline constexpr uint32_t kGround = 0x9AA17716, kNote = 0xFFE1ECF1;       // behind the window of the Configuration program; its line about unsaved changes (0xAABBGGRR)
// ---- the menu
inline rex::ui::PauseMenuStyle make_pause_style() {
    using namespace rex::ui::pause_menu; PauseMenuStyle s; s.uppercase = true; auto& l = s.layout; l.row_height = 60; l.row_gap = 7; l.row_padding = 32; l.title_top = 78; l.title_height = 86; l.rows_top = 226; l.panel_top = 196; l.panel_gap = 66; l.panel_padding = 40; l.setting_gap = 5; l.footer_bottom = 34; l.focused_shift = 8;
    constexpr Color dust = 0xF1ECE1FF, dim = 0xB9BDA5FF, black = 0x000000D0, dark = 0x13160FFF, white = 0xFFFFFFFF;
    s.title = { 58, dust, black, 3, 4 };
    s.row = { 26, dust, black, 2, 2 };
    s.row_focused = { 28, dark };
    s.row_open = { 26, 0xFFFFFFFF, black, 2, 2 };
    s.panel_title = { 31, dust, black, 2, 2 };
    s.help = { 19, 0xE6D3C8FF, black, 1, 1 };
    s.tab = { 18, dim, black, 1, 1 };
    s.tab_open = { 19, 0xFFFFFFFF, black, 1, 2 };
    s.setting = { 19, 0xE6D3C8FF, black, 1, 1 };
    s.setting_focused = { 19, white, black, 1, 2 };
    s.value = { 18, 0xE6D3C8FF, black, 1, 1 };
    s.value_focused = { 18, white, black, 1, 2 };
    s.restart = { 15, 0xFF9253FF };
    s.restart_focused = { 15, 0xFFC8A8FF, black, 1, 1 };
    s.box_title = { 32, dust, black, 2, 2 };
    s.box_text = { 19, 0xE6D3C8FF, black, 1, 1 };
    s.button = { 22, dust, black, 1, 1 };
    s.button_focused = { 23, dark };
    s.footer = { 17, 0xE6D3C8FF, black, 1, 1 };
    s.scrim = join({ { Fill({}, Down(0x0C0D0AB0, 0x080807D0)) }, stripes(), { Fill({ WindowNear(), WindowNear(), WindowFar(), { 0.30f, 0, true } }, Down(0x00000090, 0x00000000)) } });
    s.title_part = { Fill({ Near(0), Far(5), Near(640), Far(6.5f) }, Across(0xF3B591FF, 0xF3B59100)), Fill({ Near(0), Far(3), Near(72), Far(9) }, Flat(0xDC6E2EFF)) };
    s.column = panel(30);
    s.help_panel = panel(0);
    s.settings_panel = panel(0);
    s.box = panel(0);
    s.box_scrim = { Fill({}, Flat(0x000000B4)) };
    s.row_part = { Fill({ Near(26), Far(1), Far(-26), Far(2) }, Across(0xF3B59130, 0xF3B59106)) };
    s.row_focused_part = bright(2);
    s.row_open_part = marked(0);
    s.tabs_part = { Fill({ Near(0), Far(-1), Far(0), Far(0.5f) }, Across(0xBC6634B0, 0x3B432D60)) };
    s.tab_open_part = { Fill({}, Down(0x343A2900, 0x4B543CC0)), Fill({ Near(0), Far(-3), Far(0), Far(0) }, Flat(0xF9782EFF)) };
    s.setting_part = { Fill({}, Across(0x0000004C, 0x00000030)) };
    s.setting_focused_part = marked(1);
    s.settings_help = { Fill({}, Flat(0x00000068)) };
    s.button_part = { Polygon(plate(0, 6), Down(0xBC6634FF, 0x624230FF)), Polygon(plate(-1.5f, 6), Down(0x31342BFF, 0x1D1F1AFF)) };
    s.button_focused_part = bright(0);
    s.footer_part = { Fill({ WindowNear(), Near(-22), WindowFar(), WindowFar() }, Down(0x00000000, 0x000000C8)) };
    s.arrow = 0xB9BDA5A0;
    s.arrow_focused = 0xFFFFFFFF;
    s.track = 0xE6D3C82C;
    s.track_focused = 0x00000080;
    s.mark = 0xD97F4BFF;
    s.mark_focused = 0xFFFFFFFF;
    s.scroll_track = 0x00000080;
    s.scroll_thumb = 0xD97F4BFF;
    s.key_fill = 0xE6D3C8FF;
    s.key_edge = 0x7E5740FF;
    s.key_text = 0x13160FFF;
    s.pad_fill = 0x13160FFF;
    s.pad_edge = 0xBC663490;
    return s;
}
// ---- the panel over the game (photo mode); its rows are setting_part and setting_focused_part, it stands on `box`
struct PanelInk { uint32_t title, line, tab, tab_open, tab_line, text, focused, grey, arrow, track, bar, bar_focused, knob, thumb, hint, note; };
inline PanelInk panel_ink() { return { 0xF1ECE1FF, 0xF9782EFF, 0xB9BDA5FF, 0xFFFFFFFF, 0xD97F4B90, 0xE6D3C8FF, 0xFFFFFFFF, 0xAFB39BFF, 0xB9BDA5B0, 0xE6D3C830, 0xD97F4BFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xD97F4BFF, 0xE6D3C8FF, 0xF9782EFF }; }
// ---- the numbers over the game
inline rex::ui::perf_overlay::Theme make_perf_theme() {
    rex::ui::perf_overlay::Theme t; t.box = 0x13160FD4; t.border = 0xD97F4BFF; t.text = 0xF1ECE1FF; t.label = 0xB9BDA5FF; t.graph_line = 0xF1ECE1FF; t.graph_fill = 0xD97F4B60; t.graph_target = 0xF1ECE150; t.graph_spike = 0xAFB594FF; t.text_size = 24; t.small_text_size = 18; t.border_width = 1.5f; t.uppercase = true; t.corner = 0; return t;
}
// ---- the setup window and the picture while something is prepared. w, h: the size of the part that is drawn, in units. The first argument is for looks with pictures from the player's copy; this one has none
inline SetupLook make_setup_look(bool, float, float) {
    using namespace rex::ui::pause_menu; SetupLook s;
    s.width = 700; s.margin = 56; s.above = 40; s.below = 34; s.reach = 6; s.font_size = 0.92f; s.capitals = true;
    s.ground = join({ { Fill({}, Down(0x20231CFF, 0x0C0D0AFF)) }, stripes() });
    s.screen = join({ panel(18), { Fill({ Near(0), Near(-18), Near(90), Near(-12) }, Flat(0xDC6E2EFF)) } });
    s.button = { Polygon(plate(0, 6), Down(0xBC6634FF, 0x624230FF)), Polygon(plate(-1.5f, 6), Down(0x31342BFF, 0x1D1F1AFF)) };
    s.button_lit = { Polygon(plate(0, 6), Down(0xFFFFFFFF, 0xBC6634FF)), Polygon(plate(-1.5f, 6), Down(0xFFB88FFF, 0xDC6E2EFF)) };
    s.shine = { Polygon(plate(-1.5f, 6), Down(0xFFFFFF38, 0xFFFFFF10)) };
    s.pressed = { Polygon(plate(0, 6), Flat(0x00000028)) };
    s.track = { Fill({}, Flat(0x624230FF)), Fill(Inset(1.5f), Down(0x0B0C09FF, 0x1B1D18FF)) };
    s.bar = { Fill(Inset(1.5f), Down(0xFFB88FFF, 0xDC6E2EFF)), Fill({ Far(-7), Near(1.5f), Far(-1.5f), Far(-1.5f) }, Flat(0xDC6E2EFF)) };
    s.text = 0xF1ECE1; s.text2 = 0xCACEB8; s.off = 0xAFB39B; s.head = 0xFFFFFF; s.head2 = 0xCACEB8; s.link = 0xFB975C; s.line = 0x624230; s.on_button = 0xF1ECE1; s.on_main = 0x13160F; s.success = 0xB5BA9B; s.caution = 0xFF9253; s.error = 0xFF8D9C;
    return s;
}
}
