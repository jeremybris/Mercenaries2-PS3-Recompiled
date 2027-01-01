// Above 60 pictures a second: the game's speed stays right. TMX_TRACE_RATE=1 logs every two seconds what the game's clock measures, what it makes of it, and what the physics gets.
#include "game.h"
#include "own.h"
#include "rate.h"
#include <algorithm>
#include <bit>
#include <cmath>
namespace tmx::rt {
static Own clock_step, physics, handed_over, time_goes;
static s32 signals = -1; static float goes = -1;
static float single(const u8* p) { return std::bit_cast<float>(ld32(p)); }
static bool told() { static const bool on = getenv("TMX_TRACE_RATE") != nullptr; return on; }
static u32 whole_pictures; static double physics_time; static u32 physics_calls, physics_steps;
static constexpr u32 CONFIG = 0x1A421A0;                               // PgSysFramerate: the mode, a mode that goes before it, the display's rate, how many of its signals a picture takes at least and at most
// The game counts a picture as so many of the display's signals, rounded up, and takes 60 of them a second for granted: at 120 each picture counted twice as long as it was, and all of the game's world ran up to twice as fast.
// So it is told the true rate. At most two signals are counted (1/30 s); above that it takes the time it worked, without the wait, which is too short. The same 1/30 s stays the limit here
//
// And it waits for whole signals: with 120 of them a picture that needs 17 ms instead of 16 was shown after 25, with 60 of them after 33. On land the work lies right at such an edge, so the pictures came by turns after 16.7 and 25 ms
// (the stutters of a player's run of 29 December 2026). So a picture is worth several short signals now, FINE of them at least: the limit stays, and who is late comes 2 ms (120) or 4 ms (60) later. TMX_FINE_SIGNALS=1: as before
static constexpr u32 OWN = 60;
static u32 fine(u32 rate) { static const u32 n = [] { const char* e = getenv("TMX_FINE_SIGNALS"); return e && atoi(e) > 0 ? std::min((u32)atoi(e), 8u) : 4u; }(); return rate > 125 ? std::min(n, 2u) : n; }      // 125: "display" gives 122 on a display of 120
static u32 true_rate() { const u32 r = rate_now(); return r ? r : RATE_MOST; }      // 0 is "unlimited"
void rate_changed(u32 fps) { const u32 rate = fps ? fps : RATE_MOST; rate_by_signal = rate > OWN || (rate == OWN && fine(rate) > 1); signals_a_second = rate_by_signal ? rate * fine(rate) : 0; }      // below 60 the kit holds the pictures, and the signal is the console's
// Does the game load, or stand in its main menu? It loads a piece in each picture: held at 60 pictures a second player 2 came in 13 s later
static bool loads(const u8* m) { const u32 game = ld32(m + 0x19B7288); if (!game) return true; const u32 now = ld32(m + game + 4); for (u32 s : { 0u, 0x51BFF7B1u, 0x38929BF7u, 0x20BC86EAu, 0x96FB0F27u, 0x05CE7A0Cu, 0x7E289119u, 0x9B7AD367u }) if (now == s) return true; return false; }
bool game_loads(const u8* m) { return loads(m); }
static void set_clock(u8* m) {
    static u32 before = OWN, was[4]; static constexpr u32 AT[4] = { 12, 16, 20, 24 }; const u32 rate = rate_by_signal ? std::max(OWN, true_rate()) : OWN, n = rate_by_signal ? fine(rate) : 1, signals = rate * n;
    if (signals == before) return;
    if (!was[0]) { if (single(m + CONFIG + 8) != (float)OWN || !ld32(m + CONFIG + 12)) return; for (int i = 0; i < 4; i++) was[i] = ld32(m + CONFIG + AT[i]); }      // not filled in yet, or not what we know. The least and the most signals of a picture, and the same two for the game's other way of running
    st32(m + CONFIG + 8, std::bit_cast<u32>((float)signals)); for (int i = 0; i < 4; i++) st32(m + CONFIG + AT[i], i & 1 ? (was[i] * signals + OWN - 1) / OWN : was[i] * n);
    log("the game's clock: %u signals a second, %u to %u in a picture (%u to %u)", signals, ld32(m + CONFIG + 12), ld32(m + CONFIG + 16), ld32(m + CONFIG + 20), ld32(m + CONFIG + 24)); before = signals;
}
// Two helpers have a least time in each picture, whatever the picture's time is, so above 60 they would run faster than at 60:
// the one of DAA50 takes 1/30 s at least (its own constant): twice the picture's time, as at 60; the ropes (13CE00) take one step of 1/30 s at least: they get their turn every 1/60 s
static constexpr u32 LEAST_TIME = 0xFB65E0; static bool rope_turn = true;
static void set_helpers(u8* m, float step) {
    static bool changed; static float since; const bool above = rate_by_signal && true_rate() > 60;
    if (above) { since += step; rope_turn = since >= 0.0166f; if (rope_turn) since = std::min(since - 1.0f / 60, 1.0f / 60); if (since < 0) since = 0; } else { since = 0; rope_turn = true; }
    if (!above && !changed) return;
    st32(m + LEAST_TIME, std::bit_cast<u32>(above ? std::min(1.0f / 30, 2 * step) : 1.0f / 30)); changed = above;
}
static Own rope; static TM_FUNC(own_rope) { if (rope_turn) rope(c, m); }
// What the game counts by pictures and not by time (found by reading, each checked twice). share: how much of a picture at 60 this time is; 1 at 60 and below, where nothing is changed
// While the game stands still its step is 0, but such places go on in each picture: then the real time counts
static float picture_time = 1.0f / 60;
static float share(double time) { if (time <= 0) time = picture_time; return rate_by_signal && true_rate() > 60 ? std::min(1.0f, (float)(time * 60)) : 1.0f; }
static void put(u8* p, float v) { st32(p, std::bit_cast<u32>(v)); }
struct Cell { u8* p; u32 was; Cell(u8* at, float v) : p(at), was(ld32(at)) { put(at, v); } ~Cell() { st32(p, was); } };      // a number of the game's, changed for one call
static float physics_step(const u8* m) { return single(m + 0x11846E8); }
enum { SWING, CLAIMS, GOALS, DANGER, FEAR, CAMERA, PLANE, TURNING, PROJECTILE, WINCH, CRUSH, HELPERS }; static u32 used[HELPERS];
// Hanging parts gather time and move only by whole 1/60 s, but the time was thrown away in each picture: at 120 they stood still. Kept until there is enough of it
static Own swing; static TM_FUNC(own_swing) {
    u8* o = m + (u32)c.r[3]; const float t = single(o + 0xA8); u32 at[3]; for (int i = 0; i < 3; i++) at[i] = ld32(o + 0xD0 + 4 * i);
    const bool above = rate_by_signal && true_rate() > 60 && t > 0, keep = above && t < 0.01666f; swing(c, m);
    if (keep) { used[SWING]++; put(o + 0xA8, t); for (int i = 0; i < 3; i++) st32(o + 0xD0 + 4 * i, at[i]); }
    else if (above && t < 0.2f) if (const float rest = t - std::floor(t * 60 + 0.001f) / 60; rest > 0.0005f) put(o + 0xA8, rest);      // the rest counts next time
}
// Which character has claimed what: 0.033 s off in each picture
static Own claims; static TM_FUNC(own_claims) { const float k = share(c.f[1]); if (k == 1) return claims(c, m); used[CLAIMS]++; Cell x(m + 0xFC6DD8, 0.033f * k); claims(c, m); }
// How much a character still wants each of its goals: times the goal's own factor in each picture
static Own goals; static TM_FUNC(own_goals) {
    if (const float k = share(c.f[1]); k < 1 && c.f[1] > 0) {
        u8* l = m + (u32)c.r[3]; const s32 n = std::clamp<s32>((s16)(ld32(l + 0x1E4) >> 16), 0, 8);
        for (s32 i = 0; i < n; i++) { u8* e = l + i * 0x38; const float f = single(e + 0xC); if (f > 0 && f < 1) { used[GOALS]++; put(e + 8, single(e + 8) * std::pow(f, k - 1)); } }
    }
    goals(c, m);
}
// From which side danger came
static Own danger; static TM_FUNC(own_danger) { const float k = share(c.f[2]); if (k == 1) return danger(c, m); used[DANGER]++; Cell x(m + 0xFC8690, std::pow(0.986f, k)); danger(c, m); }
// How much a character feels under fire: one up or a half down in each picture
static Own fear; static TM_FUNC(own_fear) {
    u8* p = m + (u32)c.r[3] + 0x1738; const float k = share(c.f[1]), a = single(p); fear(c, m); if (k == 1) return;
    const float b = single(p); if (b < a) { used[FEAR]++; put(p, b > 0 ? b + 0.5f * (1 - k) : std::max(0.0f, a - 0.5f * k)); } else if (std::abs(b - a - 1) < 0.001f) { used[FEAR]++; put(p, a + k); }
}
// The camera behind a vehicle: what the stick says is smoothed by a fixed share in each picture
static u8* camera_of; static float camera_was[2], camera_k = 1;
static void camera_smooth() {
    if (!camera_of) return; const float r = (1 - std::pow(0.8f, camera_k)) / 0.2f; used[CAMERA]++;
    for (int i = 0; i < 2; i++) if (const float v = single(camera_of + 0x630 + 4 * i); v != 0) put(camera_of + 0x630 + 4 * i, camera_was[i] + (v - camera_was[i]) * r);
    camera_of = nullptr;
}
static Own camera, camera_turn;
static TM_FUNC(own_camera) {
    u8* o = m + (u32)c.r[3]; camera_k = share(c.f[1]); if (camera_k == 1) return camera(c, m);
    camera_was[0] = single(o + 0x630); camera_was[1] = single(o + 0x634); camera_of = o; camera(c, m); camera_smooth();
}
static TM_FUNC(own_camera_turn) { camera_smooth(); camera_turn(c, m); }
// A plane loses half of its slip in each step
static Own plane; static TM_FUNC(own_plane) { const float k = share(c.f[1]); if (k == 1) return plane(c, m); used[PLANE]++; Cell x(m + 0xFB74D0, -(1 - std::pow(0.5f, k))); plane(c, m); }
// A vehicle on four springs: how much its turning is damped in each step
static Own turning; static TM_FUNC(own_turning) { const float k = share(c.f[1]); if (k == 1) return turning(c, m); used[TURNING]++; u8* p = m + (u32)c.r[3] + 0xCC; const float d = single(p); Cell x(p, d <= 0 ? d : d < 1 ? 1 - std::pow(1 - d, k) : std::max(1.0f, d * k)); turning(c, m); }
// The load on a helicopter's winch takes a tenth of the helicopter's speed in each step. Its own speed stands 10h after the new one, both on the caller's stack
static Own set_speed; static TM_FUNC(own_set_speed) {
    if ((u32)c.lr == 0x12EA0C) if (const float k = share(physics_step(m)); k < 1) { used[WINCH]++; u8* p = m + (u32)c.r[4]; const float r = (1 - std::pow(0.9f, k)) / 0.1f; for (int i : { 0, 8 }) { const float v = single(p + 0x10 + i); put(p + i, v + (single(p + i) - v) * r); } }
    set_speed(c, m);
}
// What a boat or the like runs over is hurt by a 30th in each step, and right after that it brakes the boat by a fixed push
static Own hurt; static TM_FUNC(own_hurt) { if ((u32)c.lr == 0x184718) { const float k = share(physics_step(m)); put(m + 0xFB91E0, -k / 6000); if (k < 1) { used[CRUSH]++; c.f[2] *= k; } } hurt(c, m); }
// A wobbling projectile gets a random push in each step: twice as many half as long spread less, by the root of it. One that turns steadily turns by a fixed angle in each step
static Own projectile; static TM_FUNC(own_projectile) {
    const float k = share(c.f[1]); u8* o = m + (u32)c.r[4];
    if (k == 1 || !(ld32(o + 0x9C) & 0x04000000) || !ld32(o) || !ld32(o + 0xC) || ld32(o + 8) != ld32(m + ld32(o) + 0x48)) return projectile(c, m);
    u8* e = m + ld32(o + 0xC); const bool wobbles = e[0x1C] != 0; const float by = wobbles ? 1 / std::sqrt(k) : k; e += wobbles ? 0xC : 0; used[PROJECTILE]++;
    Cell x(e, single(e) * by), y(e + 4, single(e + 4) * by), z(e + 8, single(e + 8) * by); projectile(c, m);
}
// Two constants of the point that drags dust behind a vehicle, and the time three small actions of characters give their script
static void set_constants(u8* m, float step) {
    static bool changed; const float k = share(step); if (k == 1 && !changed) return;
    put(m + 0xFB7384, std::pow(0.95f, k)); put(m + 0xFB738C, 1 - std::pow(0.95f, k)); put(m + 0xFC7674, 0.033f * k); changed = k != 1;
}
// The clock r3 gets the time since the last picture in f1 and leaves the game's step at +1C
static TM_FUNC(own_clock) {
    u8* t = m + (u32)c.r[3]; const double measured = c.f[1];
    set_clock(m);
    signals = -1; goes = -1; const u64 before = micros(); static u64 last_step = before; static bool lengthened;
    if (lengthened) c.f[1] = (double)(before - last_step) / 1e6;       // what was measured leaves this waiting out, and in that way of running it is the game's step: the game went at a third of its speed. The game limits it itself
    last_step = before; lengthened = false; clock_step(c, m);
    // With somebody else in the game the clock runs in its other way: the time as it was measured, and one signal of waiting (+14) in each picture. One was a whole picture on the console, so it is a whole picture here
    // (seen with two copies on 29 December 2026: 143 pictures a second at 60, and all that counts by pictures more than twice as fast)
    if (const u32 n = rate_by_signal ? fine(std::max(OWN, true_rate())) : 1; n > 1 && ld32(t + 0x14) == 1 && ld32(m + CONFIG + 12) != 1 && !loads(m)) { st32(t + 0x14, n); lengthened = true; whole_pictures++; }
    { static u64 last = before; const float step = single(t + 0x1C); picture_time = step > 0 ? step : std::clamp((float)(before - last) / 1e6f, 0.001f, 1.0f / 30); last = before; set_helpers(m, picture_time); set_constants(m, picture_time); }
    if (told()) {
        static u64 last; static u32 shown; static double sum; sum += single(t + 0x1C);
        if (sum > 12 && shown < 100) { shown++; log("one: since the last %5u us, measured %5.0f us, clock took %5u us, step %5.0f us, clock says %d %d, signals %d, goes %.3f", (u32)(before - last), measured * 1e6, (u32)(micros() - before), single(t + 0x1C) * 1e6, ld32(t + 0x10), ld32(t + 0x14), signals, goes); } last = before;
        static u64 since = micros(); static double in, out; static u32 n; in += measured; out += single(t + 0x1C); n++;
        if (const u64 now = micros(); now - since >= 2000000) {
            log("clock: %.3f s passed, %u pictures, measured %.3f s, the game's steps %.3f s, physics %.3f s in %u calls and %u steps; mode %d/%d rate %g signals %d..%d, clock says %d %d", (double)(now - since) / 1e6, n, in, out, physics_time, physics_calls, physics_steps, ld32(m + CONFIG), ld32(m + CONFIG + 4), single(m + CONFIG + 8), ld32(m + CONFIG + 12), ld32(m + CONFIG + 16), ld32(t + 0x10), ld32(t + 0x14));
            log("whole pictures %u; above 60: swing %u, claims %u, goals %u, danger %u, fear %u, camera %u, plane %u, turning %u, projectile %u, winch %u, crush %u", whole_pictures, used[0], used[1], used[2], used[3], used[4], used[5], used[6], used[7], used[8], used[9], used[10]);
            since = now; in = out = physics_time = 0; n = physics_calls = physics_steps = 0;
        }
    }
}
static TM_FUNC(own_physics) { const double time = c.f[1]; physics(c, m); physics_time += time; physics_calls++; physics_steps += ld32(m + 0x11846EC); }
static TM_FUNC(own_over) { handed_over(c, m); signals = (s32)c.r[3]; }
static TM_FUNC(own_goes) { time_goes(c, m); goes = (float)c.f[1]; }
void rate_ready() { clock_step.take(0x3D09E0, own_clock); rope.take(0x13CE00, own_rope);
    swing.take(0x1F8F40, own_swing); claims.take(0x448258, own_claims); goals.take(0x49A928, own_goals); danger.take(0x4A9FA0, own_danger); fear.take(0x4B5B10, own_fear); camera.take(0x5FDE80, own_camera); camera_turn.take(0x5FD690, own_camera_turn);
    plane.take(0x11CD10, own_plane); turning.take(0x173FC0, own_turning); set_speed.take(0x1540C8, own_set_speed); hurt.take(0x10C688, own_hurt); projectile.take(0x442190, own_projectile);
    if (told()) { physics.take(0xFE4F8, own_physics); handed_over.take(0xF8B88, own_over); time_goes.take(0x369278, own_goes); } }
}
