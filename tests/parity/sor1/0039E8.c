/*
 * $0039E8 sor1_frame_step: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80D 01
 * @sweep FFFF00 0 0 --set8 FFB88D 01
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB80A 00
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB80A 0F
 * @mutant s/if (left != 0u) return;/if (left > 1u) return;/
 * @mutant s/0x51u, 1u/0x51u, 0u/
 * @mutant s/frame < frames ? frame : 0u/frame <= frames ? frame : 0u/
 * @mutant s/frame < frames ? frame : 0u/frame/
 * @mutant s/    sor1_frame_time(player);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_frame_step(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0039E8u, call, "sor1_frame_step", 0u)
