/*
 * $0125AA sor2_kind24_dash: the enemy in A2, the dispatcher's D3.B. The
 * dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared. A hit's sound reads the Z80 bus in the driver;
 * since 2026-12-07 those captures replay, and the speeds cleared after a
 * hit have mutants.
 *
 * @every 1
 * @from 75230
 * @mutant s/OBJ_SPEED_2A) \* 3u/OBJ_SPEED_2A) * 2u/
 * @mutant s/> 5) return;/> 6) return;/
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u) != 0u/OBJ_FLAGS_1E) \& 0x02u) != 0u/
 * @mutant s/OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A))/OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2E))/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0002u);/sor2_w16(self + OBJ_STATE, 0x0004u);/
 * @mutant s/^                sor2_w32(self + OBJ_SPEED_X, 0u);//
 * @mutant s/^                sor2_w32(self + OBJ_SPEED_Y, 0u);//
 * @mutant s/if ((sor2_r8(self + OBJ_HIT) \& 0x02u) != 0u) {/if ((sor2_r8(self + OBJ_HIT) \& 0x04u) != 0u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_dash(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0125AAu, call, "sor2_kind24_dash", 2u)
