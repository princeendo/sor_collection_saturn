/*
 * $0034CA sor1_knocked_up: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB85E B9 --set8 FFB85F 00 --set8 FFB830 02 --set8 FFB858 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB840 55 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB860 0A --set8 FFB85E B9 --set8 FFB85F 00 --set8 FFB830 03 --set8 FFB858 00 --set8 FFB84C B9 --set8 FFB84D 80 --set8 FFB840 55 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --setreg A0 FFFFB800
 * @mutant /sor1_knocked_up(uint32_t player/,/^}/s/| 2u/| 1u/
 * @mutant /sor1_knocked_up(uint32_t player/,/^}/s/    sor1_let_go(player);//
 * @mutant /sor1_knocked_up(uint32_t player/,/^}/s/0x5Cu/0x5Au/
 * @mutant /sor1_knocked_up(uint32_t player/,/^}/s/0xFFFB0000u/0xFFFA0000u/
 * @mutant /sor1_knocked_up(uint32_t player/,/^}/s/    sor1_clear_4c(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_knocked_up(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0034CAu, call, "sor1_knocked_up", 0u)
