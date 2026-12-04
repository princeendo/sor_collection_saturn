/*
 * $00AFF8 sor2_jump_attack_state: the object in A2, the dispatcher's
 * D3.B (for $004CBE's $0048E6). Its callers ($00B47A, $00B516) read no
 * register it leaves; work RAM is compared.
 *
 * @every 36
 * @unreplayable
 * @sweep 18 -2 2 --set8 4A 00
 * @sweep 2 -64 64 --step 4 --set8 4A 00 --poke 6A 200
 * @sweep 18 -1 1 --set8 4A 00 --or8 1E 01 --set8 A6 FF
 * @sweep 18 -1 1 --set8 4A 01
 * @sweep 5E -8 8 --set8 4A 00 --set8 18 00 --set8 19 02
 * @sweep 2E -3 3 --set8 4A 00 --set8 18 00 --set8 19 02
 * @sweep 18 -1 1 --set8 4A 00 --or8 48 04
 * @mutant s/if (n == 0u) return false;/if (n == 1u) return false;/
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u/OBJ_FLAGS_1E) \& 0x02u/
 * @mutant s/if (sor2_r8(self + OBJ_HIT_LANDED) == 0u) return;//
 * @mutant s/clear8(self + OBJ_FLAGS_48, 0x04u);//
 * @mutant s/if ((sor2_r8(self + OBJ_FLAGS_48) \& 0x04u) != 0u) return;//
 * @mutant s/OBJ_FRAME) > 4) return;/OBJ_FRAME) > 5) return;/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/if ((next \& 0x80000000u) == 0u \&\& /if (/
 * @mutant s/ \&\& (sor2_r32(self + OBJ_HEIGHT) \& 0x80000000u) == 0u) {/) {/
 * @mutant s/sor2_sound_request(SOUND_LAND);//
 * @mutant s/(uint16_t)(x - 1u) : (uint16_t)(x + 1u)/(uint16_t)(x + 1u) : (uint16_t)(x - 1u)/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, next);//
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);//
 * @mutant s/sor2_w8(self + OBJ_HIT_LANDED, 0xFFu)/sor2_w8(self + OBJ_HIT_LANDED, 0x7Fu)/
 * @mutant s/sor2_hit_test(self, d3);//
 * @mutant s/0x02u) != 0u) sor2_w8(self + OBJ_HIT_LANDED/0x02u) == 0u) sor2_w8(self + OBJ_HIT_LANDED/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_jump_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00AFF8u, call, "sor2_jump_attack_state", 2u)
