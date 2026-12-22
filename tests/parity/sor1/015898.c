/*
 * $015898 sor1_boss_animation: the boss A0. No result.
 *
 * @mutant s/0x55) \* 4/0x55) * 0/
 * @mutant s/sor1_r16(boss + 8u));$/0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_animation(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x015898u, call, "sor1_boss_animation", 0u)
