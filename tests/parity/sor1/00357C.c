/*
 * $00357C sor1_clear_4c: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB840 05 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB840 05 --setreg A0 FFFFB800
 * @mutant s/0x4Cu, 0u/0x4Cu, 1u/
 * @mutant s/0x40u, 0u/0x40u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_clear_4c(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00357Cu, call, "sor1_clear_4c", 0u)
