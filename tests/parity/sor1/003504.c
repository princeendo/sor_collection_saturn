/*
 * $003504 sor1_let_go: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB860 00 --set8 FFB85E B9 --set8 FFB85F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 00 --setreg A0 FFFFB800
 * @mutant s/if (sor1_r8(player + 0x60u) == 0u) return;//
 * @mutant s/0x51u, 2u/0x51u, 3u/
 * @mutant s/0x60u, 0u/0x60u, 1u/
 * @mutant s/0x5Eu, 0u/0x5Eu, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_let_go(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003504u, call, "sor1_let_go", 0u)
