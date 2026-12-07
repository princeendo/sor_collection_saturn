/*
 * $017FC4 sor2_kind22_air_attack_state: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM is compared. The sweeps take
 * frame 1, the animation's end, and held (+$49 bit 4, the holder player
 * 1 at $FFEF00).
 *
 * @from 42940
 * @every 1
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 01
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 01 --or8 1E 01
 * @sweep 0E 0 1 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00
 * @mutant s/sor2_r16(self + OBJ_FRAME) == 1u/sor2_r16(self + OBJ_FRAME) == 2u/
 * @mutant s/if ((sor2_r8(self + OBJ_FLAGS_1E) \& 0x01u) == 0u) return;/if ((sor2_r8(self + OBJ_FLAGS_1E) \& 0x02u) == 0u) return;/
 * @mutant s/| 0x0020u));/| 0x0022u));/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0020u);/sor2_w16(self + OBJ_STATE, 0x0022u);/
 * @mutant s/    if (sor2_hold_reaction(self)) return;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_air_attack_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017FC4u, call, "sor2_kind22_air_attack_state", 2u)
