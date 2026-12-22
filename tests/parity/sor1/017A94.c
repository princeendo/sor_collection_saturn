/*
 * $017A94 sor1_boss_x_to: the boss A0, its target A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 00 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 01 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 FF --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 01 --set8 FFB811 40 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB810 00 --set8 FFB811 00 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @mutant s/? 0xFFu : 0u/? 0x01u : 0u/
 * @mutant s/? (uint16_t)-d : d;$/? d : d;/
 * @mutant s/0x10u, \&before/0x0Cu, \&before/
 * @mutant s/0x60u, before/0x60u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_x_to(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x017A94u, call, "sor1_boss_x_to", 0u)
