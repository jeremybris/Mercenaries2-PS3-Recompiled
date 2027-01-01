// "Recomp" in the game's own Options, in the main menu as in the pause menu: resolution, frame rate and the other settings of this PC version. Each change works at once and is written into user/settings.ini.
//
// The game's menus are Flash films (Scaleform GFx 2) that it opens from memory. Nothing on the disc is changed: when the game opens one of the two films, it gets a copy of the player's own film with two things
// of ours added at the end of its first picture: names for two of the film's rows, so that a script may make more of them, and our script (src/film/*.py, made into bytecode by tools/film_script.py). The script draws
// the page and hears the buttons; it asks for something with FSCommand:Recomp, and the answer goes back by a call into the film.
// TMX_RECOMP_MENU=0: the films stay as they are. TMX_TRACE_MENU=1: films and questions go into the log.
#include "game.h"
#include "online.h"
#include "own.h"
#include "film_scripts.h"
#include "hdr.h"
#include "programs.h"
#include "rate.h"
#include "splitscreen.h"
#include "../../launcher/src/pc_settings.h"                              // the kit's, found from its runtime/src
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>
namespace tmx::rt {
static Own film_opens, film_says;
static bool traced() { static const bool on = getenv("TMX_TRACE_MENU") != nullptr; return on; }
// ---- no limit of the frame rate while the game loads: it loads a piece in every picture, so at 30 the start took 42 s instead of 15 and a mission 18 instead of 10
static constexpr u32 LOADS_AT_MOST = 90000;                            // milliseconds: if the film that ends the loading never comes
static constexpr u32 MISSION_LOADS_ON = 8000;                          // after the films of the mission: a film of the story and a second loading screen, 8.3 s at 60
static std::atomic<u64> loads_until{ micros() / 1000 + LOADS_AT_MOST };      // of micros() / 1000; from the start of the program on. 0: nothing is loaded
static std::atomic<bool> rate_chosen; static std::atomic<u32> held{ 0 };                                     // the player's rate, while it is lifted
static void loading_film(const std::string& name) { split::film(name);                    // the last films before the main menu and before the mission: the loading is over
    if (name.find("loadingscreen") != name.npos) loads_until = micros() / 1000 + LOADS_AT_MOST; else if (name.find("shell.gfx") != name.npos) loads_until = 0; else if (loads_until && (name.find("topbar.gfx") != name.npos || name.find("minimap.gfx") != name.npos)) loads_until = micros() / 1000 + MISSION_LOADS_ON;
}
void menu_flip(u8*) {                                                  // the game's own thread, between two pictures
    static u32 kept = ~0u; if (rate_chosen.exchange(false)) kept = ~0u; const u32 most = split::rate_most(), now = rate_now(); const bool loads = !most && micros() / 1000 < loads_until;      // two play: no lifting, for the game opens its loading film also when somebody comes in
    if (loads && now && now < own_rate) { held = now; rate_set(own_rate); } else if (!loads) if (const u32 h = held.exchange(0)) rate_set(h);
    if (most) { if (const u32 r = rate_now(); !r || r > most) { kept = r; rate_set(most); } } else if (kept != ~0u) { rate_set(kept); kept = ~0u; }      // two games at once are twice the work
}
// ---- the settings
struct Choice { const char *value, *label; };
struct Row { const char *label, *help, *key; std::vector<Choice> choices; };
static const char* const HDR = "hdr", *const PAPER = "hdr_scene", *const PEAK = "hdr_peak";
static const char* const ONLINE = "online", *const ADDRESS = "online_address", *const SPLIT = "split_screen", *const PLAYER2 = "player2";
static const std::vector<Row>& table() {
    static const std::vector<Choice> off_on = { { "0", "Off" }, { "1", "On" } };
    static const std::vector<Row> t = {
        { "Resolution", "How finely the game is drawn. Higher is sharper and needs a faster graphics card.", "resolution", { { "1280x720", "1280 x 720" }, { "1920x1080", "1920 x 1080" }, { "2560x1440", "2560 x 1440" }, { "3840x2160", "3840 x 2160" }, { "display", "Display" } } },
        { "Frame Rate", "The most frames per second. 120 needs a fast PC and a 120 Hz display.", "frame_rate", { { "30", "30 fps" }, { "60", "60 fps" }, { "120", "120 fps" } } },
        { "VSync", "Waits for the display before showing a frame. Off can tear.", "vsync", off_on },
        { "Fullscreen", "Borderless covers the whole screen. Alt+Enter or F11 switches at any time.", "screen_mode", { { "0", "Off" }, { "1", "Borderless" } } },
        { "Window Size", "The size of the window when Fullscreen is off.", "window_size", { { "1280x720", "1280 x 720" }, { "1600x900", "1600 x 900" }, { "1920x1080", "1920 x 1080" }, { "2560x1440", "2560 x 1440" } } },
        { "Internal Resolution", "Above 100%: smoother edges, but more work for the graphics card.", "supersampling", { { "1", "100%" }, { "1.25", "125%" }, { "1.5", "150%" }, { "1.75", "175%" }, { "2", "200%" } } },
        { "HDR", "Lights brighter than white, for a display with HDR switched on in Windows.", HDR, off_on },
        { "Paper White", "HDR: how bright white is, in the game and in its menus. 200 is usual, more for a bright room.", PAPER, {} },      // both sliders: light_step
        { "Peak Brightness", "HDR: the brightest light your display can show. Auto asks the display.", PEAK, {} },
        { "Show Frame Rate", "Shows the frames per second in a corner. F2 switches at any time.", "overlay", { { "off", "Off" }, { "basic", "On" }, { "advanced", "Advanced" } } },
        { "Night Mode", "Brings quiet and loud closer together, for playing at a low volume.", "night_mode", off_on },
        { "Vibration", "How strongly the controller shakes.", "vibration", { { "0", "Off" }, { "25", "25%" }, { "50", "50%" }, { "75", "75%" }, { "100", "100%" } } },
        { "Swap R1/R2, L1/L2", "Swapped: R1 does what R2 does and L1 what L2 does, and the other way round. For controllers.", "swap_shoulders", { { "off", "Off" }, { "on", "Swapped" } } },
        { "Stick Deadzone", "Ignores small movements of the sticks. Raise it if a worn stick drifts.", "deadzone", { { "0", "Off" }, { "5", "5%" }, { "10", "10%" }, { "15", "15%" }, { "20", "20%" } } },
        { "Online Play", "", ONLINE, off_on },                          // both kept in user/online.ini (src/online.cpp)
        { "Friend", "Internet play: copy the host's address, then press left or right here.", ADDRESS, {} },
        { "Split-Screen", "Two players on this PC in the campaign. Each player needs a controller, or one of them the keyboard.", SPLIT, { { "0", "Off" }, { "1", "Side by Side" }, { "2", "Top and Bottom" } } },      // user/splitscreen.ini (src/splitscreen.cpp)
        { "Player 2", "", PLAYER2, {} },
    };
    static const std::vector<Row> second = [] { std::vector<Row> r; for (auto& x : t) if (!strcmp(x.key, "vibration") || !strcmp(x.key, "swap_shoulders") || !strcmp(x.key, "deadzone") || x.key == PLAYER2) r.push_back(x); return r; }();      // player 2's half: what belongs to the controller
    return split::second() ? second : t;
}
// ---- HDR. Paper white goes for the scene and for signs and menus alike; the kit keeps the two apart (hdr_scene, hdr_menus)
static bool slider(const Row& r) { return r.key == PAPER || r.key == PEAK; }
static const std::vector<int>& nits(const Row& r) {                   // the places of a slider
    static const std::vector<int> paper = [] { std::vector<int> v; for (int n = 80; n <= 500; n += 10) v.push_back(n); return v; }(), peak = [] { std::vector<int> v; for (int n = 250; n <= 4000; n += n < 1000 ? 50 : 100) v.push_back(n); return v; }(); return r.key == PAPER ? paper : peak;
}
static bool automatic(const Row& r) { return r.key == PEAK && pc::value(PEAK) == "auto"; }
static double nits_now(const Row& r) { return automatic(r) ? hdr::peak_first() : atof(pc::value(r.key).c_str()); }
static double bar(const Row& r) {                                     // how far the slider is, 0 .. 1; -1: no slider. The peak by the eye, not by the number: from 250 to 500 is as far as from 2000 to 4000
    if (!slider(r)) return -1; const double a = nits(r).front(), b = nits(r).back(), n = std::clamp(nits_now(r), a, b); return r.key == PEAK ? std::log(n / a) / std::log(b / a) : (n - a) / (b - a);
}
static void slide(const Row& r, int way) {                            // left of the peak's first place is Auto
    static u64 last; static const char* of; if (of == r.key && micros() - last < 45000) return; last = micros(); of = r.key;      // the game sends a held button with every picture: once through the slider in two seconds
    const auto& v = nits(r); const double n = nits_now(r); int to = 0;
    if (automatic(r)) { if (way < 0) return; to = v.front(); }
    else if (way > 0) { for (int x : v) if (x > n) { to = x; break; } if (!to) return; } else { for (int x : v) if (x < n) to = x; if (!to && r.key == PAPER) return; }
    const std::string s = to ? std::to_string(to) : "auto"; const bool ok = pc::keep(r.key, s) && (r.key == PEAK || pc::keep("hdr_menus", s)); log("menu: %s = %s%s", r.key, s.c_str(), ok ? "" : ", but it was not kept");
}
static void hdr_choices() {                                           // the kit's own rows know fewer places
    std::vector<pc::Choice> paper, peak; for (int n : nits({ "", "", PAPER, {} })) paper.push_back({ std::to_string(n), std::to_string(n), "", "" }); for (int n : nits({ "", "", PEAK, {} })) peak.push_back({ std::to_string(n), std::to_string(n), "", "" });
    pc::set_choices("hdr_scene", 0, paper, { "Own value", "", "", "" }); pc::set_choices("hdr_menus", 0, paper, { "Own value", "", "", "" }); pc::set_choices("hdr_peak", 1, peak, { "Own value", "", "", "" });
}
static std::string help(const Row& r) {
    if (r.key == HDR || slider(r)) { const std::string why = hdr::why_not(); if (!why.empty()) return why; if (slider(r) && !hdr::wish.on) return std::string(r.help) + " Works with HDR on."; }
    if (r.key == PLAYER2) return split::second() ? "Press right to leave the game." : "Player 2 joins with START on the other controller. With one controller: press right here, go on with the keyboard, then press START.";
    return r.key == ONLINE ? "Two players on two PCs. You are " + online::choice().name + ": " + online::state() + "." : r.help; }
static std::string shown(const Row& r) {
    if (slider(r)) { char b[40]; snprintf(b, sizeof b, automatic(r) ? "Auto (%.0f)" : "%.0f nits", nits_now(r)); return b; } if (r.key == HDR && !hdr::why_not().empty()) { const auto d = hdr::display(); return hdr::wish.on ? "On (not active)" : !d.on && d.able ? "Off in Windows" : "Not available"; }      // the pause menu has no line for the reason
    if (r.key == SPLIT) return r.choices[split::choice().layout].label; if (r.key == PLAYER2) return split::state();
    if (r.key == ONLINE) return r.choices[online::choice().play].label; if (r.key == ADDRESS) return online::shown_address();
    const std::string v = pc::value(r.key); for (auto& x : r.choices) if (v == x.value) return x.label; pc::Row p; return pc::row(r.key, p) && !p.text().empty() ? p.text() : v; }
static void step(const Row& r, int way) {
    if (slider(r)) { slide(r, way); return; } if (r.key == HDR && !hdr::wish.on && !hdr::why_not().empty()) { log("menu: no HDR: %s", hdr::why_not().c_str()); return; }
    if (r.key == SPLIT) { split::Choice c = split::choice(); const u32 to = (u32)std::clamp((int)c.layout + way, 0, 2); if (to == c.layout) return; c.layout = to; split::change(c); log("menu: split-screen = %u", c.layout); return; } if (r.key == PLAYER2) { split::press(); return; }
    if (r.key == ONLINE) { online::Choice c = online::choice(); c.play = !c.play; online::change(c); log("menu: online play = %d", c.play); return; } if (r.key == ADDRESS) { online::step_address(way); return; }
    if (!strcmp(r.key, "frame_rate")) { loads_until = 0; held = 0; rate_chosen = true; }      // the choice made here counts
    const int n = (int)r.choices.size(); int at = -1; const std::string v = pc::value(r.key); for (int i = 0; i < n; i++) if (v == r.choices[i].value) at = i;
    if (at < 0) at = way > 0 ? -1 : n;                                // a value of the file that is none of the choices
    for (int i = 0; i < n; i++) { at = (at + way + n) % n; if (pc::keep(r.key, r.choices[at].value)) { log("menu: %s = %s", r.key, r.choices[at].value); return; } if (pc::value(r.key) == r.choices[at].value) { log("menu: %s = %s, but settings.ini cannot be written", r.key, r.choices[at].value); return; } log("menu: %s cannot be %s", r.key, r.choices[at].value); }      // not possible on this PC: the next one
}
// ---- calls into the film, on the game's thread, inside its question
struct Value { bool number; double n; std::string s; };
static void call_film(Ppu& c, u8* m, u32 film, const char* name, const std::vector<Value>& v) {
    static const u32 at = library_memory.take(0x1000, 0x1000); if (!at) return; u32 words = at + 0x100; auto put = [&](const std::string& s) { const u32 to = words, n = (u32)std::min<size_t>(s.size(), 400); memcpy(m + to, s.data(), n); m[to + n] = 0; words += (n + 8) & ~7u; return to; };
    const u32 path = put(name); for (size_t i = 0; i < v.size(); i++) { const u32 p = at + (u32)i * 16; st32(m + p, v[i].number ? 3 : 4); st32(m + p + 4, 0); if (v[i].number) { u64 bits; memcpy(&bits, &v[i].n, 8); st64(m + p + 8, bits); } else { st32(m + p + 8, put(v[i].s)); st32(m + p + 12, 0); } }
    u64 r[32], lr = c.lr; memcpy(r, c.r, sizeof r); const u32 entry = ld32(m + ld32(m + film) + 0x48);      // GFxMovie::Invoke(name, result, arguments, count): the game calls it the same way at 5D62E8
    c.r[1] -= 0x100; c.r[3] = film; c.r[4] = path; c.r[5] = 0; c.r[6] = at; c.r[7] = v.size(); c.r[2] = ld32(m + entry + 4); g_code[(ld32(m + entry) - g_code_begin) / 4](c, m); memcpy(c.r, r, sizeof r); c.lr = lr;
}
static void send_row(Ppu& c, u8* m, u32 film, u32 i) { const Row& r = table()[i]; call_film(c, m, film, "_root.rcSet", { { true, (double)i, "" }, { false, 0, r.label }, { false, 0, shown(r) }, { false, 0, help(r) }, { true, bar(r), "" } }); }
static TM_FUNC(own_says) {                                            // PgGuiFSCommandHandler::Callback(this, film, command, argument)
    const char* command = (const char*)m + (u32)c.r[5]; if (strcmp(command, "Recomp")) return film_says(c, m);
    if (c.r[6] && string_at((u32)c.r[6], 64) == "quit") { const HWND w = gpu::window(); log("menu: the player quits%s", w ? "" : ", but there is no window"); if (w && !split::second()) PostMessageW(w, WM_CLOSE, 0, 0); return; }      // the same way as Alt+F4: the kit waits for a save that is being written
    const u32 film = (u32)c.r[4]; const std::string s = c.r[6] ? string_at((u32)c.r[6], 64) : ""; if (traced() && s != "state") log("menu: the film says %s", s.c_str()); u32 row; int way; const u32 n = (u32)table().size() - (split::in_shell(m) ? 1 : 0);      /* the last row, Player 2, only while a game runs */
    if (s == "open") { call_film(c, m, film, "_root.rcCount", { { true, (double)n, "" } }); for (u32 i = 0; i < n; i++) send_row(c, m, film, i); }
    else if (s == "state") { static std::string told; if (n < table().size() || told == split::state()) return; told = split::state(); send_row(c, m, film, n - 1); }      // twice a second from the pause menu: this row changes by itself
    else if (sscanf(s.c_str(), "step:%u:%d", &row, &way) == 2 && row < n) { step(table()[row], way < 0 ? -1 : 1); send_row(c, m, film, row); if (table()[row].key == SPLIT && row + 1 < n) send_row(c, m, film, row + 1); if (table()[row].key == HDR) { send_row(c, m, film, row + 1); send_row(c, m, film, row + 2); } }
}
// ---- the films
struct Film { const char* name; u32 bytes; u16 plain, value; const u8* script; u32 script_bytes; };      // bytes: unpacked. plain, value: the numbers of the film's own rows, with a word and with a word and a value
static const Film films[] = {
    { "pause_menu", 218357, 76, 146, film_pause, sizeof film_pause },
    { "SHELL", 669859, 157, 0, film_shell, sizeof film_shell },
    { "SHELL", 669207, 157, 0, film_shell, sizeof film_shell } };
static u32 le16(const u8* p) { return p[0] | p[1] << 8; }
static u32 le32(const u8* p) { return le16(p) | le16(p + 2) << 16; }
static void add(std::vector<u8>& o, u32 x, u32 bytes) { while (bytes--) o.push_back((u8)x), x >>= 8; }
static void add_tag(std::vector<u8>& o, u32 code, const std::vector<u8>& body) { add(o, code << 6 | 63, 2); add(o, (u32)body.size(), 4); o.insert(o.end(), body.begin(), body.end()); }
// A rectangle of 100 x 100 for the sliders: a shape, and the clip that a script can take by its name
static constexpr u16 PIECE_SHAPE = 60000, PIECE = 60001;
static void add_piece(std::vector<u8>& o, u32 rgb) {
    std::vector<u8> s; u32 held_bits = 0, n = 0; const auto bits = [&](u32 v, u32 count) { while (count--) { held_bits = held_bits << 1 | (v >> count & 1); if (++n == 8) { s.push_back((u8)held_bits); held_bits = n = 0; } } }; const auto whole = [&] { while (n) bits(0, 1); };
    constexpr u32 SIDE = 2000; add(s, PIECE_SHAPE, 2); bits(12, 5); for (u32 v : { 0u, SIDE, 0u, SIDE }) bits(v, 12); whole(); s.push_back(1); s.push_back(0); add(s, rgb, 3); s.push_back(0);      /* one plain colour, no lines */ s.push_back(1 << 4);
    bits(0b000101, 6); bits(1, 5); bits(0, 2); bits(1, 1);              // from 0, 0 with the colour on the right hand
    for (const auto [down, by] : { std::pair{ 0u, SIDE }, { 1u, SIDE }, { 0u, 0u - SIDE }, { 1u, 0u - SIDE } }) { bits(3, 2); bits(10, 4); bits(0, 1); bits(down, 1); bits(by, 12); } bits(0, 6); whole(); add_tag(o, 2, s);
    std::vector<u8> c; add(c, PIECE, 2); add(c, 1, 2); std::vector<u8> put{ 6 }; add(put, 1, 2); add(put, PIECE_SHAPE, 2); put.push_back(0); add_tag(c, 26, put); add(c, 1 << 6, 2); add(c, 0, 2); add_tag(o, 39, c);
}
// ---- QUIT in the main menu: a sixth name on the belt of bullets. The five of the game are pictures, strips of one texture of the player's film; ours is put together from their letters
static constexpr u16 QUIT_PLAIN = 60002, QUIT_LIT = 60003, QUIT = 60004, LETTERS = 8, BELT = 150, EXTRAS = 148, EXTRAS_PLAIN = 144, EXTRAS_LIT = 147, EXTRAS_TEXT = 146;      // the last five: the game's own numbers
struct Letter { double u, v, w, h, x, y, size = 1, turn = 0; };        // from the texture, pixels; where its middle goes, and turned by how many degrees
static std::vector<Letter> quit_letters(double down) {                 // from CONTINUE, which lies there twice: dark with a light edge, and 50 lower light with a dark edge
    std::vector<Letter> l; const auto put = [&](double u, double v, double w, double h, double x) { l.push_back({ u, v + down, w, h, x + w / 2 - 60, v + h / 2 - 38.5 }); };
    put(133, 14, 12, 37, 0); put(178, 14, 23, 37, 12);                  // the left of C and the right of O: round and closed, with an edge on both sides
    put(317, 14, 34, 37, 35); put(267, 14, 16, 37, 69); put(234, 14, 35, 13, 85); put(234, 27, 32, 24, 85);      // U, I, T; beside the foot of T begins the next letter of the game
    l.push_back({ 266.5, 30 + down, 16.5, 20, 28.5 - 60, 43.5 - 38.5, 0.65, -45 }); return l;      // the foot of I, small and turned, makes a Q of the O
}
struct Bits { std::vector<u8> s; u32 held = 0, n = 0; void put(int v, u32 count) { while (count--) { held = held << 1 | ((u32)v >> count & 1); if (++n == 8) { s.push_back((u8)held); held = n = 0; } } } void whole() { while (n) put(0, 1); } void word(u32 v) { s.push_back((u8)v); s.push_back((u8)(v >> 8)); } };
static void add_letters(std::vector<u8>& o, u16 shape, const std::vector<Letter>& l) {
    struct Point { int x, y; }; std::vector<std::array<Point, 4>> at; int a = 99999, b = -99999, c = 99999, d = -99999; const auto cosine = [](const Letter& x) { return std::cos(x.turn * 3.14159265358979 / 180) * x.size; }; const auto sine = [](const Letter& x) { return std::sin(x.turn * 3.14159265358979 / 180) * x.size; };
    for (auto& x : l) { std::array<Point, 4> p; const double k = cosine(x), s = sine(x); for (int i = 0; i < 4; i++) { const double h = (i == 1 || i == 2 ? 0.5 : -0.5) * x.w, v = (i > 1 ? 0.5 : -0.5) * x.h; p[i] = { (int)std::lround((x.x + h * k - v * s) * 20), (int)std::lround((x.y + h * s + v * k) * 20) }; a = std::min(a, p[i].x); b = std::max(b, p[i].x); c = std::min(c, p[i].y); d = std::max(d, p[i].y); } at.push_back(p); }
    Bits t; t.word(shape); t.put(16, 5); for (int v : { a, b, c, d }) t.put(v, 16); t.whole(); t.s.push_back((u8)l.size());
    for (auto& x : l) { const double k = cosine(x), s = sine(x), u = x.u + x.w / 2, v = x.v + x.h / 2; const auto fixed = [](double n) { return (int)std::lround(n * 20 * 65536); }; t.s.push_back(0x40); t.word(LETTERS); t.put(1, 1); t.put(22, 5); t.put(fixed(k), 22); t.put(fixed(k), 22); t.put(x.turn != 0, 1); if (x.turn != 0) { t.put(22, 5); t.put(fixed(s), 22); t.put(fixed(-s), 22); } t.put(16, 5); t.put((int)std::lround((x.x - u * k + v * s) * 20), 16); t.put((int)std::lround((x.y - u * s - v * k) * 20), 16); t.whole(); }
    t.s.push_back(0); t.s.push_back(4 << 4);                           // no lines; four bits for the number of a filling
    for (size_t i = 0; i < l.size(); i++) { const auto& p = at[i]; t.put(0b000101, 6); t.put(16, 5); t.put(p[0].x, 16); t.put(p[0].y, 16); t.put((int)i + 1, 4); for (int j = 0; j < 4; j++) { t.put(3, 2); t.put(14, 4); t.put(1, 1); t.put(p[(j + 1) % 4].x - p[j].x, 16); t.put(p[(j + 1) % 4].y - p[j].y, 16); } }
    t.put(0, 6); t.whole(); add_tag(o, 22, t.s);
}
struct Tag { u32 at, body, n, code; };
static std::vector<Tag> tags_of(const std::vector<u8>& t, u32 at, u32 end) {      // empty: it does not come out even
    std::vector<Tag> v; while (at + 2 <= end) { const u32 h = le16(&t[at]); u32 n = h & 63, body = at + 2; if (n == 63) { if (at + 6 > end) return {}; n = le32(&t[at + 2]); body = at + 6; } if (n > end - body) return {}; v.push_back({ at, body, n, h >> 6 }); at = body + n; if (!(h >> 6)) break; } return at == end ? v : std::vector<Tag>{}; }
static void add_sprite(std::vector<u8>& o, u16 id, u16 picture, bool with_text) {      // one picture; the lit one also has the game's unseen text, by whose length the shadow is measured
    std::vector<u8> c; add(c, id, 2); add(c, 1, 2); std::vector<u8> p{ 6 }; add(p, 1, 2); add(p, picture, 2); p.push_back(0); add_tag(c, 26, p);
    if (with_text) { p = { 0x26 }; add(p, 2, 2); add(p, EXTRAS_TEXT, 2); p.push_back(0); for (char x : std::string("text_txt")) p.push_back((u8)x); p.push_back(0); add_tag(c, 26, p); }
    add(c, 1 << 6, 2); add(c, 0, 2); add_tag(o, 39, c);
}
static u32 matrix_bytes(const u8* p, u32 most) {                      // how long a matrix of a film is; 0: longer than `most`
    u32 at = 0; const auto get = [&](u32 n) { u32 v = 0; while (n--) { if (at / 8 >= most) { at = 1 << 20; return 0u; } v = v << 1 | (p[at / 8] >> (7 - at % 8) & 1); at++; } return v; };
    for (int i = 0; i < 2; i++) if (get(1)) at += 2 * get(5); at += 2 * get(5); const u32 n = (at + 7) / 8; return n <= most ? n : 0;
}
// The names of the main menu hang on a belt of bullets, and each follows its bullet by the bullet's name. Below EXTRAS the line with the help covers the belt, and above CONTINUE a bullet is free: so all five go up by one, and QUIT gets the
// place of EXTRAS. The bullets get each other's names, the five names the angles of their new bullets, and QUIT is a copy of EXTRAS with other pictures. False: the film is not as expected, and nothing has changed
static bool add_quit(std::vector<u8>& t, u32& at) {
    static constexpr struct { u32 bullet, name; const char* called; } rows[] = { { 17, 26, "continuebullet_mc" }, { 15, 30, "newgamebullet_mc" }, { 13, 34, "loadgamebullet_mc" }, { 11, 38, "optionsbullet_mc" }, { 9, 42, "extrasbullet_mc" }, { 7, 44, "quitbullet_mc" } };
    const u32 first = 8 + (5 + (t[8] >> 3) * 4 + 7) / 8 + 4; Tag belt{}, extras{}; for (const auto& x : [&] { std::vector<Tag> v; for (u32 p = first; p < at;) { const u32 h = le16(&t[p]); u32 n = h & 63, body = p + 2; if (n == 63) n = le32(&t[p + 2]), body = p + 6; v.push_back({ p, body, n, h >> 6 }); p = body + n; } return v; }()) if (x.code == 39 && x.n > 4) { if (le16(&t[x.body]) == BELT) belt = x; if (le16(&t[x.body]) == EXTRAS) extras = x; }
    if (!belt.n || !extras.n) return false;
    std::vector<u8> ours{ (u8)QUIT, (u8)(QUIT >> 8), t[extras.body + 2], t[extras.body + 3] }; int plain = 0, lit = 0;
    for (auto& x : tags_of(t, extras.body + 4, extras.body + extras.n)) { const size_t to = ours.size(); ours.insert(ours.end(), t.begin() + x.at, t.begin() + x.body + x.n); if (x.code != 26 || x.n < 5 || !(t[x.body] & 2)) continue; u8* id = &ours[to + x.body - x.at + 3]; const u16 is = (u16)le16(id), be = is == EXTRAS_PLAIN ? (plain++, QUIT_PLAIN) : is == EXTRAS_LIT ? (lit++, QUIT_LIT) : is; id[0] = (u8)be; id[1] = (u8)(be >> 8); }
    if (plain != 2 || lit != 1) return false;
    const auto placed = [&](std::vector<u8>& o, u32 depth, u32 what, const std::vector<u8>& matrix, const std::string& called) { std::vector<u8> p{ 0x26 }; add(p, depth, 2); add(p, what, 2); p.insert(p.end(), matrix.begin(), matrix.end()); p.insert(p.end(), called.begin(), called.end()); p.push_back(0); add_tag(o, 26, p); };
    std::vector<u8> made(t.begin() + belt.body, t.begin() + belt.body + 4); std::vector<u8> angle[6]; u32 rest = 0, bullets = 0, names = 0;
    for (auto& x : tags_of(t, belt.body + 4, belt.body + belt.n)) {      // the first picture of the belt; what comes after it only moves things
        if (x.code == 1) { rest = x.at; break; } const u8* p = &t[x.body]; const u32 depth = x.code == 26 && x.n > 5 ? le16(p + 1) : 0; int b = -1, n = -1; for (int i = 0; i < 6; i++) { if (depth && rows[i].bullet == depth) b = i; if (depth && rows[i].name == depth) n = i; }
        if (b < 0 && n < 0) { made.insert(made.end(), t.begin() + x.at, t.begin() + x.body + x.n); continue; }
        if ((*p & ~0x20) != 6) return false; const u32 long_ = matrix_bytes(p + 5, x.n - 5); if (!long_ || (*p & 0x20 && long_ + 6 > x.n)) return false; const u32 what = le16(p + 3);
        if (b >= 0) { angle[b].assign(p + 5, p + 5 + long_); placed(made, depth, what, angle[b], rows[b].called); bullets++; continue; }
        if (n > 4 || angle[n].empty() || !(*p & 0x20)) return false; placed(made, depth, what, angle[n], std::string((const char*)p + 5 + long_, x.n - 5 - long_ - 1)); names++;
    }
    if (!rest || bullets != 6 || names != 5) return false; placed(made, rows[5].name, QUIT, angle[5], "quit_btn"); made.insert(made.end(), t.begin() + rest, t.begin() + belt.body + belt.n);
    std::vector<u8> o; add_letters(o, 60005, quit_letters(0)); add_letters(o, 60006, quit_letters(50)); add_sprite(o, QUIT_PLAIN, 60005, false); add_sprite(o, QUIT_LIT, 60006, true); add_tag(o, 39, ours); add_tag(o, 39, made);
    const u32 old = belt.body + belt.n - belt.at; t.erase(t.begin() + belt.at, t.begin() + belt.at + old); t.insert(t.begin() + belt.at, o.begin(), o.end()); at += (u32)o.size() - old; return true;
}
// The film with our part in front of the end of its first picture; empty: not one of ours, or not as expected
static std::vector<u8> with_ours(const u8* p, u32 size) {
    if (size < 32 || (memcmp(p, "CFX", 3) && memcmp(p, "GFX", 3))) return {}; const u32 bytes = le32(p + 4); const Film* f = nullptr; for (auto& x : films) if (x.bytes == bytes) f = &x; if (!f) return {};
    std::vector<u8> t(8 + ((bytes + 0xFFF) & ~0xFFFu)); memcpy(t.data(), p, 8);      // the game's films are filled up to whole pages of 1000, and only the head says how long they are
    if (*p == 'G') { if (size < bytes) return {}; memcpy(t.data(), p, bytes); } else if (!gpu::inflate(p + 8, size - 8, t.data() + 8, t.size() - 8) && !gpu::inflate(p + 8, size - 8, t.data() + 8, bytes - 8)) { log("menu: a film of %u bytes cannot be unpacked", bytes); return {}; }
    t.resize(bytes);
    u32 at = 8 + (5 + (t[8] >> 3) * 4 + 7) / 8 + 4; bool named = false, plain = false, value = !f->value; 
    for (;;) {
        if (at + 6 > bytes) return {}; const u32 head = le16(&t[at]), code = head >> 6; u32 n = head & 63, body = at + 2; if (n == 63) n = le32(&t[at + 2]), body = at + 6; if (n > bytes - body || !code) return {};
        if (code == 1000) named = std::string((const char*)&t[body], n).find(f->name) != std::string::npos;      // the exporter's note with the film's name
        if (code == 39 && n >= 2) { plain |= le16(&t[body]) == f->plain; value |= le16(&t[body]) == f->value; }
        if (code == 1) break; at = body + n;
    }
    if (!named || !plain || !value) { log("menu: the film %s is not as expected, Recomp is left out", f->name); return {}; }
    std::vector<u8> ours, names; if (!f->value && !split::second() && !add_quit(t, at)) log("menu: the belt of the main menu is not as expected, QUIT is left out"); const auto name = [&](u16 id, const char* s) { add(names, id, 2); names.insert(names.end(), s, s + strlen(s) + 1); }; add(names, f->value ? 3 : 2, 2); name(PIECE, "rcBarPiece"); name(f->plain, "rcPlainRow"); if (f->value) name(f->value, "rcValueRow");
    add_piece(ours, f->value ? 0x7AD8E8 : 0x0A1A1A);      /* red first: pale gold on the dark rows of the pause menu, dark on the main menu's paper */ add_tag(ours, 56, names); add_tag(ours, 12, std::vector<u8>(f->script, f->script + f->script_bytes)); t.insert(t.begin() + at, ours.begin(), ours.end());
    t[0] = 'G'; for (u32 i = 0; i < 4; i++) t[4 + i] = (u8)(t.size() >> 8 * i); log("menu: Recomp is in the film %s", f->name); return t;
}
static TM_FUNC(own_opens) {                                           // answers with the file in memory: +10 its bytes, +14 how many, +18 where it is read
    std::string way; if (traced()) { u32 sp = (u32)c.r[1]; char b[24]; snprintf(b, sizeof b, " %X", (u32)c.lr); way = b; for (int i = 0; i < 14 && sp; i++) { sp = ld32(m + sp + 4); if (!sp) break; snprintf(b, sizeof b, " %X", ld32(m + sp + 20)); way += b; } }
    film_opens(c, m); const u32 file = (u32)c.r[3]; if (!file) return; if (!way.empty()) log("menu: film %s opened by%s", string_at(file + 0x1C, 0x7F).c_str(), way.c_str()); const u32 at = ld32(m + file + 0x10), size = ld32(m + file + 0x14); if (!at || size < 32) return; loading_film(string_at(file + 0x1C, 0x7F));
    static const bool page = [] { const char* e = getenv("TMX_RECOMP_MENU"); return !e || *e != '0'; }(); if (!page) return;
    if (traced()) log("menu: film %s, %u bytes at %X, %u unpacked", string_at(file + 0x1C, 0x7F).c_str(), size, at, le32(m + at + 4));
    static SRWLOCK lock = SRWLOCK_INIT; struct Made { u32 at, size; std::string of; }; static std::vector<Made> made; AcquireSRWLockExclusive(&lock);
    const Made* use = nullptr; for (auto& x : made) if (x.of.size() == size && !memcmp(x.of.data(), m + at, size)) use = &x;
    if (!use) if (const std::vector<u8> t = with_ours(m + at, size); !t.empty()) if (const u32 to = library_memory.take(((u32)t.size() + 0xFFF) & ~0xFFFu, 0x1000)) { memcpy(m + to, t.data(), t.size()); made.push_back({ to, (u32)t.size(), std::string((const char*)m + at, size) }); use = &made.back(); }
    if (use) { st32(m + file + 0x10, use->at); st32(m + file + 0x14, use->size); } ReleaseSRWLockExclusive(&lock);
}
void menu_ready() { hdr_choices(); film_opens.take(0x5B9378, own_opens); film_says.take(0x5BA300, own_says); }
}
