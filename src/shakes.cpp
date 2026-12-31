// The controller shakes when a gun is fired and when the player, or the vehicle they sit in, loses health. Asked for by the person the port is for: "the player will lose bullets in the user interface or their health bar will go down".
//
// The signs on the screen have three watchers for that: GuiAmmoUpdate, GuiHealthUpdate and GuiVehicleHealthUpdate. In each picture each of them looks at the value, compares it with what the sign shows, and wakes the sign when it differs.
// They keep their game's own work; behind it we compare too. So what is felt is what is seen. TMX_TRACE_SHAKES=1: each change goes into the log. TMX_HURT=15: for tests, the player really loses 15 every 5 seconds
#include "game.h"
#include "input.h"
#include "own.h"
#include <algorithm>
#include <bit>
#include <cstdlib>
namespace tmx::rt {
static bool traced() { static const bool on = getenv("TMX_TRACE_SHAKES") != nullptr; return on; }
static float single(const u8* m, u32 at) { return std::bit_cast<float>((u32)ld32(m + at)); }
// What a sign showed last. A watcher that did not look for a while (a level is loaded, the player comes back to life) begins anew, and so does one that looks at somebody or something else now
struct Shown { u32 whom = 0, what = 0; float value = 0; u64 at = 0; };
static float lost(Shown& s, u32 whom, u32 what, float value, float least) {
    const u64 t = micros(); const bool same = s.at && t - s.at < 500000 && s.whom == whom && s.what == what; s.at = t; const float down = same ? s.value - value : 0;
    if (same && down > 0 && down < least) return 0;                   // too little to be felt: it adds up
    s.whom = whom; s.what = what; s.value = value; return down > 0 ? down : 0;
}
static u32 asked(Ppu& c, u8* m, u32 at, u32 whom, u32 of = 0) {                    // a small function of the game's that only looks something up, from behind a watcher
    u64 r[32], lr = c.lr, ctr = c.ctr; double f[14]; for (int i = 0; i < 32; i++) r[i] = c.r[i]; for (int i = 0; i < 14; i++) f[i] = c.f[i];
    c.r[1] -= 0x100; c.r[2] = 0x104EB98; c.r[3] = (u64)(s64)(s32)whom; c.r[4] = (u64)(s64)(s32)of; g_code[(at - g_code_begin) / 4](c, m); const u32 result = (u32)c.r[3];
    for (int i = 0; i < 32; i++) c.r[i] = r[i]; for (int i = 0; i < 14; i++) c.f[i] = f[i]; c.lr = lr; c.ctr = ctr; return result;
}

// (watcher): the player's character at +24, the bullets in the gun at +28 (-1: none are shown). In a vehicle with a gun it is that gun's. Another gun in the hands has other bullets, and that is no shot
// In a seat without a gun of its own the sign shows no number, but some seats let the player fire the gun in their hands: then its own record is asked (table 2A9FA8, the bullets at +30)
static Own ammo; static TM_FUNC(own_ammo) {
    const u32 w = (u32)c.r[3]; ammo(c, m); const u32 who = ld32(m + w + 0x24); s32 n = (s32)ld32(m + w + 0x28); if (!who) return;
    const u32 hands = asked(c, m, 0x432778, who), seat = asked(c, m, 0x430A08, who); u32 gun = hands * 31 + seat; static Shown s; static u64 last;
    if (n < 0 && !seat && hands) if (const u32 t = asked(c, m, 0x2A9FA8, 0)) if (const u32 r = asked(c, m, ld32(m + t + 8) & 8 ? 0x31F340 : 0x31E918, t + 0x18, hands)) n = ld16(m + r + 0x30), gun = ~gun;
    if (n < 0) { s.at = 0; return; }
    if (const float down = lost(s, who, gun, (float)n, 0.5f); down > 0) {
        const u64 t = micros(); const bool single_shot = t - last > 350000; last = t; if (single_shot) input::shake(0, 190, 110, 90); else input::shake(0, 120, 60, 60);      // one after the other: lighter, so that each is felt
        if (traced()) log("shakes: a shot, %d left in %08X, %s", n, gun, single_shot ? "alone" : "in a row");
    }
}
static void blow(const char* of, float down, float most, float now) {
    const float part = std::clamp(most > 0 ? down / most : 0.f, 0.f, 0.25f) * 4; input::shake(0, (uint8_t)(90 + 165 * part), (u32)(120 + 280 * part), (u32)(80 + 220 * part)); if (traced()) log("shakes: %s lost %.2f, %.2f of %.2f left", of, down, now, most);
}
// (watcher): the character at +20, its health at +24, the most it can have at +28
static Own health; static TM_FUNC(own_health) {
    const u32 w = (u32)c.r[3]; static const float hurts = [] { const char* e = getenv("TMX_HURT"); return e ? (float)atof(e) : 0.f; }(); static u64 next;
    if (hurts > 0 && micros() > next) { next = micros() + 5000000; if (const u32 h = asked(c, m, 0x34B5C8, ld32(m + w + 0x20))) if (const float v = single(m, h + 4); v > hurts) st32(m + h + 4, std::bit_cast<u32>(v - hurts)); }
    health(c, m); const u32 who = ld32(m + w + 0x20); if (!who) return; const float now = single(m, w + 0x24), most = single(m, w + 0x28); static Shown s;
    if (const float down = lost(s, who, ld32(m + w + 0x28) + m[w + 0x2C], now, most * 0.002f); down > 0) blow("the player", down, most, now);
}
// (watcher): the character at +20, the vehicle's health at +28, the most at +2C, and whether they sit in one at +30
static Own vehicle; static TM_FUNC(own_vehicle) {
    const u32 w = (u32)c.r[3]; vehicle(c, m); const u32 who = ld32(m + w + 0x20); static Shown s; if (!who || !m[w + 0x30]) { s.at = 0; return; } const float now = single(m, w + 0x28), most = single(m, w + 0x2C);
    if (const float down = lost(s, who, ld32(m + w + 0x2C), now, most * 0.002f); down > 0) blow("the vehicle", down, most, now);
}
void shakes_ready() { ammo.take(0x57ACF0, own_ammo); health.take(0x57BE28, own_health); vehicle.take(0x57BBC0, own_vehicle); }
}
