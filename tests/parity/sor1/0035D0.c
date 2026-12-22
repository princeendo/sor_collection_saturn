/*
 * $0035D0 sor1_state_animation: a jump to $00B1A2: the player A0, the table A1, the offset D0. No result.
 *
 * @mutant s/sor1_animation_start(player, animations, offset)/sor1_animation_start(player, animations, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_animation(in->a[0], in->a[1], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0035D0u, call, "sor1_state_animation", 0u)
