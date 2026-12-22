/*
 * $017B42 sor1_boss_stop: the boss A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB91C 00 --set8 FFB91D 01 --set8 FFB91E 00 --set8 FFB91F 02 --set8 FFB920 00 --set8 FFB921 03 --set8 FFB922 00 --set8 FFB923 04 --set8 FFB924 00 --set8 FFB925 05 --set8 FFB926 00 --set8 FFB927 06 --setreg A0 FFFFB900
 * @mutant s/sor1_stop(boss); }/(void)boss; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_stop(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x017B42u, call, "sor1_boss_stop", 0u)
