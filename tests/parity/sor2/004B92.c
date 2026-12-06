/*
 * $004B92 sor2_thrown_hit_test: the thrown object in A2, from $010E82
 * and others, which read no register it leaves; work RAM is compared.
 * Sweeps: its X and Y moved across the objects (hits and misses), thrown
 * by an enemy (+$32 bit 1: the players only), the most damage, the duel,
 * facing either way.
 *
 * @every 2
 * @nohold-every 1
 * @sweep 02 -64 64 --step 4
 * @sweep 06 -48 48 --step 4
 * @sweep 02 -64 64 --step 8 --or8 32 02
 * @sweep 02 -64 64 --step 8 --set8 28 00 --set8 29 7F
 * @sweep 02 -64 64 --step 8 --set8 FFFC18 00 --set8 FFFC19 02 --or8 0F 01
 * @mutant s/? 2u : 8u;/? 8u : 8u;/
 * @mutant s/uint16_t limit = (uint16_t)((uint16_t)(s_half_x + s_half_x) + o_half_x + o_half_x);/uint16_t limit = (uint16_t)((uint16_t)(s_half_x + s_half_x) + o_half_x);/
 * @mutant s/if (sor2_r16(o + OBJ_HEIGHT) == 0u) limit = (uint16_t)(limit + o_half_y);/(void)0;/
 * @mutant s/if (n > 8u) n = 8u;/if (n > 9u) n = 9u;/
 * @mutant s/sor2_w16(self + OBJ_6C, 0x0703u);/sor2_w16(self + OBJ_6C, 0x0702u);/
 * @mutant s/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) == 0u) f |= 0x01u;/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) != 0u) f |= 0x01u;/
 * @mutant s/SOUND_THROWN_HIT = 0x042Fu/SOUND_THROWN_HIT = 0x042Eu/
 * @mutant s/sor2_w32(o + OBJ_HITTER, sor2_r32(self + OBJ_THROWER));/sor2_w32(o + OBJ_HITTER, self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_thrown_hit_test(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x004B92u, call, "sor2_thrown_hit_test", 2u)
