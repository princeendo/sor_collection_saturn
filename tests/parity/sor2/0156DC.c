/*
 * $0156DC sor2_barbon_throw: Barbon in A2 (state $20), from his state
 * table; the pass reads no register it leaves; work RAM is compared.
 * Sweeps: the animation's end with +$DE bit 0 set.
 *
 * @every 1
 * @nohold-every 1
 * @sweep 1E 0 0 --or8 1E 01 --or8 DE 01
 * @mutant s/sor2_w16(self + OBJ_COUNT_50, 0x1Eu);/sor2_w16(self + OBJ_COUNT_50, 0x1Fu);/
 * @mutant s/clear_bit8(self + OBJ_FLAGS_DE, 0x01u);/clear_bit8(self + OBJ_FLAGS_DE, 0x02u);/
 * @mutant s/if ((sor2_r8(self + OBJ_FRAME_END) \& 1u) == 0u) return;/if ((sor2_r8(self + OBJ_FRAME_END) \& 1u) != 0u) return;/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 0u);/sor2_w16(self + OBJ_MOVE_D0, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0156DCu, call, "sor2_barbon_throw", 2u)
