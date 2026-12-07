/*
 * $00B0AA sor2_leap_attack_state: the object in A2, the dispatcher's D3.B
 * (for $004CBE's $0048E6). Its callers (the state dispatch at $00B47A,
 * $00B516) read no register it leaves; work RAM and the sound driver's
 * port writes are compared. Some sound requests read the Z80 or YM bus
 * (since 2026-12-07 those captures replay and are compared, landing's
 * sound $0422 too). The sweeps force: held and holding (as $00AEF4's); the
 * height -1.0 with height speeds -2.0 to 2.0 on frame 2, so it lands with
 * a height above 0, rises, or falls.
 *
 * @every 18
 * @sweep 0E 0 1 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00
 * @sweep 0E 0 1 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00
 * @sweep 2E -2 2 --set8 4A 00 --set8 1E 00 --set8 48 00 --set8 18 00 --set8 19 02 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 00 --set8 5E FF --set8 5F FF --set8 60 00 --set8 61 00
 * @mutant /^void sor2_leap_attack_state/,/^}/s/if (sor2_hit_reaction(self)) return;//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/if (sor2_hold_reaction(self)) return;//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/if (frozen(self)) return;//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/clear8(self + OBJ_FLAGS_48, 0x04u);//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/sor2_w8(self + OBJ_FLAG_9E, 0u);//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/if ((sor2_r8(self + OBJ_FLAGS_48) \& 0x04u) != 0u) return;//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/sor2_hit_test(self, d3);//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/OBJ_FRAME) > 7)/OBJ_FRAME) > 6)/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant /^void sor2_leap_attack_state/,/^}/s/if ((next \& 0x80000000u) == 0u) {/if (1) {/
 * @mutant /^void sor2_leap_attack_state/,/^}/s/or8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/if ((sor2_r32(self + OBJ_HEIGHT) \& 0x80000000u) == 0u) {/if (1) {/
 * @mutant /^static void land/,/^}/s/or8(self + OBJ_FLAGS_48, 0x04u);//
 * @mutant s/SOUND_LAND = 0x0422u/SOUND_LAND = 0x0423u/
 * @mutant /^void sor2_leap_attack_state/,/^}/s/^            sor2_w32(self + OBJ_HEIGHT, 0u);$//
 * @mutant /^void sor2_leap_attack_state/,/^}/s/OBJ_FACING) \& 0x01u) != 0u)/OBJ_FACING) \& 0x01u) == 0u)/
 * @mutant s/(uint16_t)(x + 2u) : (uint16_t)(x - 2u)/(uint16_t)(x + 1u) : (uint16_t)(x - 1u)/
 * @mutant /^void sor2_leap_attack_state/,/^}/s/^            return;$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_leap_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B0AAu, call, "sor2_leap_attack_state", 2u)
