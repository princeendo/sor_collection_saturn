/*
 * $00AEF4 sor2_moving_attack_state: the object in A2, the dispatcher's
 * D3.B (for $004CBE's $0048E6). Its callers (the state dispatch at
 * $00B47A, $00B516) read no register it leaves; work RAM and the sound
 * driver's port writes are compared. Captures through a $02xx sound
 * request (the hit test's, which polls the Z80 bus) replay like the rest;
 * the code after the hit test has its mutants. The sweeps force: the last frame with a height
 * and animation bit 1; held (+$49 bit 4, the holder at $FFF100) and
 * holding (bit 5); frames -3 to 3 from 6 with +$4B bit 3 or 2.
 *
 * @every 14
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 5F 01 --or8 0F 02
 * @sweep 0E 0 1 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00
 * @sweep 0E 0 1 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00
 * @sweep 18 -3 3 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 06 --set8 4B 08
 * @sweep 18 -3 3 --set8 4A 00 --set8 1E 00 --set8 18 00 --set8 19 06 --set8 4B 04
 * @mutant /^void sor2_moving_attack_state/,/^}/s/if (sor2_hit_reaction(self)) return;//
 * @mutant /^void sor2_moving_attack_state/,/^}/s/if (sor2_hold_reaction(self)) return;//
 * @mutant /^void sor2_moving_attack_state/,/^}/s/if (frozen(self)) return;//
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 * @mutant /^void sor2_moving_attack_state/,/^}/s/sor2_hit_test(self, d3);//
 * @mutant /^void sor2_moving_attack_state/,/^}/s/frame <= 3/frame <= 2/
 * @mutant /^void sor2_moving_attack_state/,/^}/s/frame > 9/frame > 8/
 * @mutant /^void sor2_moving_attack_state/,/^}/s/(steer \& 0x08u)/(steer \& 0x04u)/
 * @mutant /^void sor2_moving_attack_state/,/^}/s/} else if ((steer \& 0x04u) != 0u) {/} else if ((steer \& 0x04u) == 0u) {/
 * @mutant s/DASH_STEP = 0x18000u/DASH_STEP = 0x10000u/
 * @mutant /^void sor2_moving_attack_state/,/^}/s/sor2_w8(self + OBJ_FLAG_9E, 0u);//
 * @mutant /^void sor2_moving_attack_state/,/^}/s/or8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant /^void sor2_moving_attack_state/,/^}/s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);//
 * @mutant s/((sor2_r16(self + OBJ_ANIM) \& 1u) | bits)/((sor2_r16(self + OBJ_ANIM) \& 3u) | bits)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_moving_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00AEF4u, call, "sor2_moving_attack_state", 2u)
