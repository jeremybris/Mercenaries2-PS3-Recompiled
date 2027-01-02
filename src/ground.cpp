// The ground under the player.
//
// The game wakes what comes near the player (pieces of ground, houses, things) in a queue, one turn in each picture (3D3B28). If the first one in the queue is not ready it is waited for, but only so many turns: 32 if nothing is being read, else 2048.
// Then the game gives it up, and nobody asks for it again while the player stays near. On the console 32 turns are at least 1.07 s, at 120 pictures a second 0.27 s. A piece of ground that is given up has no picture and nothing to stand on.
// So a turn counts only every 1/30 s here, and what was given up is asked for again. TMX_COUNT_PICTURES=1: as the game does it
//
// The same with the wait behind a loading screen (PgWaitForStreamingGameState, 3680A8), when the player leaves the villa or is taken elsewhere: it looks whether all is loaded after ten pictures. The player is moved 0.1 s after the wait began:
// at 120 pictures a second ten of them are 0.08 s. If nothing else was being read just then, all seemed loaded before anything was asked for, and the player fell through a world that was not there (a player's log of 1 January 2027).
// So these pictures too count only every 1/30 s, and once the player was moved the wait does not end while there is nothing under them, for some seconds at most.
// TMX_COUNT_PICTURES=1 or TMX_SHORT_WAIT=1: as the game does it; TMX_SHORT_WAIT=2: and as if its pictures came without a delay, for tests: that player's fall
//
// And the game has no net: whoever falls below the world falls for ever (its height of -2048 is only for things, a fall hurts only who lands). So the player is put back where they last stood. TMX_NO_NET=1: as the game does it
// For tests: TMX_TRACE_GROUND=1 says each second where the player is and how the queue waits; TMX_DROP=SECONDS puts the player below the ground so long after the level began; TMX_FLY=SPEED carries the player over the map; TMX_GIVE_UP=1: the first waiting thing of each second is given up at once, 2: every one
#include "game.h"
#include "own.h"
#include "rt.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <vector>
namespace tmx::rt {
bool game_loads(const u8* m);      // framerate.cpp: the game loads, or stands in its main menu
namespace {
constexpr u32 FIRST = 0x1A42BF4, TURNS = 0x1A42BF8, GIVEN_UP = 0x800, GAME_STATE = 0x19B7288, IN_GAME = 0x57B5E35A, TOC = 0x104EB98, HUMAN = 0xF57028, PHYSICS = 0x11C3A80, SOLID = 0x22336FDA;
bool flag(const char* n) { const char* e = getenv(n); return e && *e && *e != '0'; }
u32 word(const u8* m, u32 at) { return (u32)ld32(m + at); }
float single(const u8* m, u32 at) { return std::bit_cast<float>(word(m, at)); }
void put(u8* m, u32 at, float v) { st32(m + at, std::bit_cast<u32>(v)); }
struct Vec { float x, y, z; };
Vec vec(const u8* m, u32 at) { return { single(m, at), single(m, at + 4), single(m, at + 8) }; }
void put(u8* m, u32 at, Vec v) { put(m, at, v.x); put(m, at + 4, v.y); put(m, at + 8, v.z); }

// The game's own functions, called from inside one of them
struct Call {
    Ppu& c; u8* m; u64 r[32], lr, ctr; double f[14];
    Call(Ppu& c, u8* m) : c(c), m(m), lr(c.lr), ctr(c.ctr) { for (int i = 0; i < 32; i++) r[i] = c.r[i]; for (int i = 0; i < 14; i++) f[i] = c.f[i]; c.r[1] = (c.r[1] - 0x200) & ~15ull; }
    ~Call() { for (int i = 0; i < 32; i++) c.r[i] = r[i]; for (int i = 0; i < 14; i++) c.f[i] = f[i]; c.lr = lr; c.ctr = ctr; }
    void go(u32 at, u32 toc = TOC) { c.r[2] = toc; g_code[(at - g_code_begin) / 4](c, m); }
    u32 operator()(u32 at, u32 a = 0, u32 b = 0, u32 d = 0, u32 e = 0, u32 g = 0) { c.r[3] = (u64)(s64)(s32)a; c.r[4] = (u64)(s64)(s32)b; c.r[5] = (u64)(s64)(s32)d; c.r[6] = (u64)(s64)(s32)e; c.r[7] = (u64)(s64)(s32)g; go(at); return (u32)c.r[3]; }
    void of(u32 actor, u32 slot, u32 a, u32 b, u32 d = 0) { const u32 t = word(m, word(m, actor) + slot); c.r[3] = a; c.r[4] = b; c.r[5] = (u64)(s64)(s32)d; go(word(m, t), word(m, t + 4)); }      // one that belongs to the actor's kind
};
u32 memory() { static const u32 at = library_memory.take(0x100, 16); return at; }
enum { PLACE = 0, HEIGHT = 0x20, FROM = 0x30, TO = 0x40, HIT = 0x50, SPEED = 0xA0 };

// ---- the queue
struct Lost { u32 guid; u64 at; u32 tries; }; std::vector<Lost> lost; std::vector<std::pair<u32, u32>> tries; u32 given_up, most_turns; u64 waits_since;
Own wake, sleep_it, streaming;
// The game itself puts something to sleep because the player has left: then it is not wanted any more
TM_FUNC(own_sleep) { if ((u32)c.lr == 0x3D40C8) { const u32 g = (u32)c.r[3]; std::erase_if(lost, [&](const Lost& l) { return l.guid == g; }); std::erase_if(tries, [&](const auto& t) { return t.first == g; }); } sleep_it(c, m); }
bool place_of(Ppu& c, u8* m, u32 guid, Vec& v) { Call call(c, m); const u32 b = memory() + PLACE; st32(m + b + 0xC, 0); if (!(call(0x34C578, guid, b) & 0xFF)) return false; v = vec(m, b); return true; }
void ask_again(Ppu& c, u8* m) {
    const u64 now = micros();
    for (size_t i = 0; i < lost.size(); i++) {
        if (now < lost[i].at) continue; const Lost l = lost[i]; lost.erase(lost.begin() + i); bool asked = false;
        { Call call(c, m); if (call(0x31E638, call(0x2A8490), l.guid)) { const u32 t = call(0x2AA818); if (word(m, t + 8) & 8) if (const u32 o = call(0x31F340, t + 0x18, l.guid); o && !(word(m, o + 0x18) & 0xC1000)) { call(0x3D3998, l.guid, 0, 1, 0, 1); asked = true; } } }      // is it still there, and not awake or waiting already: as the game asks at 3D4014 and 3D9940: 40000 waits, 80000 is awake, 1000 goes for good
        log("the ground: %08X is %s", l.guid, asked ? "asked for again" : "there or gone by now"); return;
    }
}
void gave_up(Ppu& c, u8* m, u32 guid) {
    st32(m + FIRST, 0); st32(m + TURNS, 0);                            // else the count would go on behind the number that gives up, and never reach it again
    auto t = std::find_if(tries.begin(), tries.end(), [&](const auto& x) { return x.first == guid; }); if (t == tries.end()) { tries.push_back({ guid, 0 }); t = tries.end() - 1; } const u32 n = t->second++; given_up++;
    Vec v{}; const bool placed = place_of(c, m, guid, v); if (given_up <= 200) log("the ground: the game gives up waiting for %08X at %.0f %.0f %.0f%s after %.2f s", guid, v.x, v.y, v.z, placed ? "" : " (no place)", (double)(micros() - waits_since) / 1e6);
    if (n < 6) lost.push_back({ guid, micros() + (1000000ull << n), n });      // 1, 2, 4 ... 32 s: something that is really broken must not hold up the others for ever
}

// ---- the net
struct Safe { Vec at; u64 when; }; std::vector<Safe> safe; u64 under_since, last_look; u32 rescues;
bool below(Call& call, u8* m, Vec from, float deep, u32 ignored, Vec& hit) {      // is there something solid below?
    const u32 b = memory(); put(m, b + FROM, from); put(m, b + TO, Vec{ from.x, from.y - deep, from.z }); for (u32 i = 0; i < 0x50; i += 4) st32(m + b + HIT + i, 0); call(0x137C30, b + HIT + 0x24); auto& r = call.c.r; const u32 sp = (u32)r[1]; for (u32 i = 0x70; i < 0x80; i += 4) st32(m + sp + i, 0);
    r[3] = word(m, PHYSICS); r[4] = 0; r[5] = b + FROM; r[6] = b + TO; r[7] = b + HIT; r[8] = SOLID; r[9] = (u64)(s64)(s32)ignored; r[10] = 0; call.go(0x1487F0); const bool yes = r[3] & 0xFF; if (yes) hit = vec(m, b + HIT + 0xC); return yes;
}
bool ground(Call& call, u8* m, Vec v, float& h) { const u32 b = memory() + HEIGHT; call.c.f[1] = v.x; call.c.f[2] = v.z; const bool yes = call(0x128230, 0, 0, b, 0) & 0xFF; h = single(m, b); return yes; }      // false: no piece of ground is there
bool water(Call& call, u8* m, Vec v, float& h) { const u32 b = memory(); put(m, b + FROM, v); call.c.f[1] = 0.05; const bool yes = call(0x23FA50, 0x131FAD0, b + FROM, b + HEIGHT, 0) & 0xFF; h = single(m, b + HEIGHT); return yes; }      // at or below the water
void move(Ppu& c, u8* m, u32 guid, u32 actor, Vec to) {                // the order of the game's own Object.SetPosition (542250)
    Call call(c, m); const u32 b = memory(); if (word(m, actor) == HUMAN) { put(m, actor + 0x174, to.y); put(m, actor + 0x170, 0.f); }      // a fall is measured from where it began: it begins here
    put(m, b + SPEED, Vec{}); call.of(actor, 0x94, actor, b + SPEED); st32(m + b + PLACE + 0xC, 0); call(0x34C578, guid, b + PLACE); put(m, b + PLACE, to); st32(m + b + PLACE + 0xC, word(m, b + PLACE + 0xC) + 1); call(0x34B9E0, guid, b + PLACE);
    call.of(actor, 0x88, actor, b + PLACE, ~0u); put(m, b + TO, to); call.of(actor, 0x8C, actor, b + TO, ~0u); put(m, b + SPEED, Vec{}); call.of(actor, 0x94, actor, b + SPEED);
}
// The vehicle someone sits in, as the game's own Object.InVehicle (5413F0) finds it: the rider's seat, then the seat's vehicle. 0: on foot
u32 vehicle_of(Call& call, u32 guid) {
    for (const u32 table : { 0x2A9468u, 0x2A9388u }) { const u32 t = call(table); const s32 l = (s32)call(0x31AF88, t + 0x50, guid, ~0u); if (l < 0) return 0; guid = call(0x31B068, t + 0x34, call(0x31B048, t + 0x50, (u32)l)); if (!guid) return 0; } return guid;
}
float far_from(Vec a, Vec b) { return std::hypot(a.x - b.x, a.z - b.z); }
void look(Ppu& c, u8* m) {
    static const bool traced = flag("TMX_TRACE_GROUND"), no_net = flag("TMX_NO_NET"); static const double drop = [] { const char* e = getenv("TMX_DROP"); return e ? atof(e) : 0; }(), fly = [] { const char* e = getenv("TMX_FLY"); return e ? atof(e) : 0; }(); static u64 began, traced_at; static bool dropped; static float last_y; static bool told_missing; static u64 stay;
    const u32 game_at = word(m, GAME_STATE); const u64 now = micros(); if (!game_at || word(m, game_at + 4) != IN_GAME) { under_since = 0; return; }
    if (now - last_look < 250000) return; last_look = now; if (!began) began = now;
    u32 guid, actor, vehicle; bool two; Vec at; float h = 0, w = 0; Vec hit{};
    { Call call(c, m); const s32 n = (s32)call(0xEEF68); if (n < 0) return; const u32 p = call(0xEEEB0, (u32)n); if (!p || !(guid = word(m, p + 0x14))) return; const u32 other = call(0xEEEB0, n ? 0 : 1); two = other && word(m, other + 0x14); if ((vehicle = vehicle_of(call, guid))) guid = vehicle; actor = call(0x10B408, guid); }
    if (!actor || !place_of(c, m, guid, at)) return; const bool human = word(m, actor) == HUMAN; const char* who = vehicle ? "the player's vehicle" : "the player";
    if ((!human && !vehicle) || !m[actor + 0x130] || !word(m, PHYSICS)) { if (traced && now - traced_at > 1000000) { traced_at = now; log("the ground: %s %08X at %.1f %.1f %.1f is not in the world", who, guid, at.x, at.y, at.z); } under_since = 0; return; }      // a film is on
    bool tile, solid, wet; { Call call(c, m); tile = ground(call, m, at, h); wet = water(call, m, at, w); solid = below(call, m, { at.x, at.y + 1, at.z }, 1000, guid, hit); }
    const u32 state = human ? word(m, actor + 0x164) : 0; const bool air = human && m[actor + 0x16C], swims = human && state >= 4;
    if (traced && now - traced_at > 1000000) { traced_at = now; log("the ground: %s %08X at %.1f %.1f %.1f, %s, ground %s %.1f, below %s %.1f, %s%sthe queue waited %u turns at most, given up %u", who, guid, at.x, at.y, at.z, vehicle ? "drives" : air ? "air" : swims ? "swims" : "stands", tile ? "there" : "MISSING", h, solid ? "solid" : "NOTHING", hit.y, wet ? "in the water, " : "", two ? "two play, " : "", most_turns, given_up); most_turns = 0; }
    if (drop > 0 && !dropped && tile && (fly <= 0 || h > 0) && (double)(now - began) / 1e6 > drop) { dropped = true; stay = now + 7000000; log("the ground: for a test %s is put below it", who); move(c, m, guid, actor, { at.x, h - 15, at.z }); return; }
    if (fly > 0 && (double)(now - began) / 1e6 > 8) {                  // a test: over the map like in a helicopter, FLY metres a second, every fourth second down to where the ground should be, for seven
        static Vec f = at; static u32 steps; static int side = 1; static float last; if (now < stay) goto flown; if (stay) { stay = 0; steps = 0; }
        f.z += (float)fly / 4; if (f.z > 3600 || f.z < -3600) f.z = -3600; if (f.x > 3000) side = -1; if (f.x < -3000) side = 1; f.x += (float)(side * fly / 8); float g = 0; bool there; { Call call(c, m); there = ground(call, m, f, g); } if (there) last = g;
        if (++steps % 16 == 0) { stay = now + 7000000; log("the ground: the flight comes down at %.0f %.0f: ground %s", f.x, f.z, there ? "there" : "MISSING"); move(c, m, guid, actor, { f.x, std::max(last, -30.f) + 2, f.z }); } else move(c, m, guid, actor, { f.x, 400, f.z }); return;
    }
flown:
    if (!air && !swims && solid && at.y - hit.y < 2 && (!tile || at.y > h - 1)) { under_since = 0; if (safe.empty() || now - safe.back().when > 500000) { safe.push_back({ at, now }); if (safe.size() > 20) safe.erase(safe.begin()); } return; }
    // Below the ground and nothing under them. Sea level lies under the whole map: who falls ends up swimming there. Where no ground is loaded nobody is moved: it may be the open sea. As soon as the ground is there, whoever fell through is below it
    const float sank = last_y - at.y; last_y = at.y; const bool falls = vehicle ? sank > 0.3f : air || swims;
    if (!falls || tile || solid) told_missing = false; else if (!told_missing) { told_missing = true; static u32 told; if (told++ < 50) log("the ground: no ground is loaded under %s at %.1f %.1f %.1f; the queue: %08X waits, %u turns; given up so far %u, not there again %zu", who, at.x, at.y, at.z, word(m, FIRST), word(m, TURNS), given_up, lost.size()); }
    const bool under = falls && !solid && tile && at.y < h - 3; if (!under) { under_since = 0; return; }
    if (!under_since) { under_since = now; log("the ground: %s is below it at %.1f %.1f %.1f, ground %s %.1f, nothing solid below, state %u, in the air for %.1f s; last stood at %.1f %.1f %.1f %.1f s ago; the queue: %08X waits, %u turns; given up so far %u, not there again %zu", who, at.x, at.y, at.z, tile ? "there" : "MISSING", h, state, human ? single(m, actor + 0x170) : 0.f, safe.empty() ? 0.f : safe.back().at.x, safe.empty() ? 0.f : safe.back().at.y, safe.empty() ? 0.f : safe.back().at.z, safe.empty() ? 0. : (double)(now - safe.back().when) / 1e6, word(m, FIRST), word(m, TURNS), given_up, lost.size()); return; }
    if (no_net || (vehicle && two) || now - under_since < 1000000) return;      // when two play, each PC would pull at the same vehicle
    Vec to{}; bool found = false; for (size_t i = safe.size(); i-- && !found;) { if (now - safe[i].when < 2000000 || far_from(at, safe[i].at) > 150) continue; to = safe[i].at; Call call(c, m); Vec x; found = below(call, m, { to.x, to.y + 1, to.z }, 5, guid, x); }
    if (!found && tile) { Call call(c, m); to = { at.x, h, at.z }; if (float level = 0; water(call, m, to, level) && level > to.y) to.y = level; found = true; } if (!found) return;      // the last places have lost their ground too: the next look tries again
    to.y += vehicle ? 1.5f : 0.5f; under_since = 0; rescues++; log("the ground: %s is put back to %.1f %.1f %.1f (%u)", who, to.x, to.y, to.z, rescues); move(c, m, guid, actor, to);
}

// Is there nothing to stand on where the player waits? Who can't be found is not waited for
bool nothing_below(Ppu& c, u8* m, Vec& at) {
    if (!word(m, PHYSICS)) return false; u32 guid; { Call call(c, m); const s32 n = (s32)call(0xEEF68); if (n < 0) return false; const u32 p = call(0xEEEB0, (u32)n); if (!p || !(guid = word(m, p + 0x14))) return false; }
    if (!place_of(c, m, guid, at)) return false; float h; Vec hit; Call call(c, m); return !below(call, m, { at.x, at.y + 1, at.z }, 1000, guid, hit) && !(ground(call, m, at, h) && at.y > h - 1);
}
TM_FUNC(own_streaming) {
    static const bool as_game = flag("TMX_COUNT_PICTURES") || flag("TMX_SHORT_WAIT"), quick = as_game && getenv("TMX_SHORT_WAIT") && atoi(getenv("TMX_SHORT_WAIT")) > 1, traced = flag("TMX_TRACE_GROUND"); static u64 began, counted, free_since; static u32 pictures; static bool held; static Vec first; const u32 it = (u32)c.r[3], at = it + 8; const u64 now = micros();
    const u32 n = word(m, at); Vec v{}; const bool nothing = nothing_below(c, m, v); if (!began || !word(m, it + 0xC)) { began = counted = now; pictures = 0; free_since = 0; held = false; first = v; } pictures++;      // +C: the seconds of this wait. The count also goes back to 0 while a player who joined waits for the host
    if (!as_game) {
        if (n && now - counted < 33000) st32(m + at, n - 1); else counted = now;      // this picture does not count
        if (n >= 9 && nothing && far_from(first, v) > 5) { if (!free_since) free_since = now; if (now - free_since < 8000000) { st32(m + at, 9); if (!held && traced) log("the ground: the loading screen stays, nothing is under the player yet"); held = true; } }
    } else if (quick && n < 10) st32(m + at, 10);
    if (traced) { u32 t; { Call call(c, m); t = word(m, call(0x2AA830) + 0x18); } const u32 a = word(m, 0x1DBA558) + 0x50000; u32 reads = 0; for (const u32 o : { 0x3C78u, 0x3C74u, 0x3C68u, 0x3C64u }) reads += word(m, a - o); if (pictures < 30 || pictures % 30 == 0) log("the ground: waits for loading: picture %u, %.3f s, count %u, %u wait, %u read, %s", pictures, (double)(now - began) / 1e6, word(m, at), t, reads, nothing ? "NOTHING below" : "ground below"); }
    streaming(c, m);
}

TM_FUNC(own_wake) {
    static const bool as_game = flag("TMX_COUNT_PICTURES"), force = flag("TMX_GIVE_UP"), all = force && atoi(getenv("TMX_GIVE_UP")) > 1; static u64 last = micros(), since, forced; const u64 now = micros(); since += std::min<u64>(now - last, 100000); last = now;
    const u32 first = word(m, FIRST), turns = word(m, TURNS); const bool mine = as_game || since >= 33000; if (mine) since = std::min<u64>(since - std::min<u64>(since, 33333), 33333); if (!turns) waits_since = now;
    if (force && first && turns && (all || now - forced > 1000000)) { forced = now; st32(m + TURNS, GIVEN_UP - 1); } else if (!mine && turns) st32(m + TURNS, 0x400);      // a picture that does not count: from here no count reaches a number that does something
    wake(c, m);
    const u32 after = word(m, TURNS); if (word(m, FIRST) == first && first) { if (after == GIVEN_UP) gave_up(c, m, first); else if (!mine && turns) st32(m + TURNS, after >= 0x400 ? turns : after); }
    most_turns = std::max(most_turns, word(m, TURNS)); if (game_loads(m)) { lost.clear(); tries.clear(); safe.clear(); under_since = 0; } else if (const u32 game_at = word(m, GAME_STATE); !as_game && word(m, game_at + 4) == IN_GAME) ask_again(c, m);      // another world: nothing of the old one counts
    look(c, m);
}
}
void ground_ready() { wake.take(0x3D3B28, own_wake); sleep_it.take(0x3D2340, own_sleep); streaming.take(0x3680A8, own_streaming); }
}
