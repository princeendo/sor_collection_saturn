/*
 * $004FB2 sor2_enemy_hit_test: the enemy in A2, the caller's D3.B (for
 * $0048E6). Its callers ($00F04E and others, which return at once) read
 * none of the registers it leaves; work RAM is compared.
 *
 * Every hit's sound request replays and is compared, the $02xx hit
 * sounds (which poll the Z80 bus in the driver) too, so the writes after
 * it (+$86, +$8A, the held flag) have mutants. The spark's power test
 * (above 8) is checked at its boundary: hits of power 8 that request a
 * $02xx sound replay now (a mutant testing above 7 is rejected).
 *
 * @every 39
 * @sweep 2 -128 128 --step 4
 * @sweep 6 -64 64 --step 2
 * @sweep 2 -128 128 --step 4 --or8 0F 01
 * @sweep FFEF5E -64 64 --step 2
 * @sweep FFF05E -64 64 --step 2
 * @sweep 2 -128 128 --step 4 --or8 FFEF48 01 --or8 FFF048 01
 * @sweep 2 -128 128 --step 4 --set8 FFF050 00 --set8 FFF051 00 --or8 FFF049 80
 * @mutant s/sor2_r16(other + OBJ_TIMER_50) != 0u ||/0 ||/
 * @mutant s/(sor2_r8(other + OBJ_FLAGS_49) \& 0x80u) == 0u ||//
 * @mutant s/k < 2u/k < 1u/
 * @mutant s/start = 0u;/start = 1u;/
 * @mutant s/side |= 0x01u;/side |= 0x00u;/
 * @mutant s/if ((into \& 0x8000u) != 0u) continue;//
 * @mutant s/half \* 2u + reach/half + reach/
 * @mutant s/if ((int16_t)y > (int16_t)top) continue;//
 * @mutant s/if ((int16_t)y < (int16_t)(uint16_t)(base - sor2_r16(other + OBJ_TALL))) continue;//
 * @mutant s/OBJ_TALL) >> 1/OBJ_TALL) >> 2/
 * @mutant s/OBJ_FLAGS_49) \& 0x02u) != 0u) {/OBJ_FLAGS_49) \& 0x04u) != 0u) {/
 * @mutant s/if (last > 8u) last = 8u;/if (last > 7u) last = 7u;/
 * @mutant s/0x0703u : 0x0303u/0x0703u : 0x0304u/
 * @mutant s/sound = SOUND_SPECIAL_HIT;/sound = 0x042Bu;/
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x02u);/or8(self + OBJ_FLAGS_49, 0x01u);/
 * @mutant s/sor2_w32(other + OBJ_HELD_BY, self);//
 * @mutant s/if ((z \& 0x8000u) != 0u) or8/if (0) or8/
 * @mutant s/0x7Fu) >> 2) + 4u)/0x7Fu) >> 2) + 3u)/
 * @mutant s/or8(other + OBJ_FLAGS_49, 0x04u);/or8(other + OBJ_FLAGS_49, 0x00u);/
 * @mutant s/sor2_w32(self + OBJ_HOLDING, other);//
 * @mutant s/sor2_w32(self + OBJ_HELD_BY, 0u);//
 * @mutant s/sor2_w32(other + OBJ_HOLDING, 0u);//
 * @mutant s/if (sor2_r16(other + OBJ_HEIGHT) != 0u) or8(other + OBJ_FLAGS_49, 0x40u);//
 * @mutant s/damage > 8u ? 0x0703u/damage > 7u ? 0x0703u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_hit_test(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x004FB2u, call, "sor2_enemy_hit_test", 2u)
