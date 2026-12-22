/*
 * $017B2C sor1_boss_depth_to: the boss A0, its target A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB914 01 --set8 FFB915 00 --set8 FFB814 01 --set8 FFB815 00 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB914 01 --set8 FFB915 00 --set8 FFB814 01 --set8 FFB815 01 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB914 01 --set8 FFB915 00 --set8 FFB814 00 --set8 FFB815 FF --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB914 01 --set8 FFB915 00 --set8 FFB814 01 --set8 FFB815 40 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB914 01 --set8 FFB915 00 --set8 FFB814 00 --set8 FFB815 00 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @mutant s/? 0xFFu : 0u/? 0x01u : 0u/
 * @mutant s/? (uint16_t)-d : d;$/? d : d;/
 * @mutant s/0x14u, \&before/0x0Cu, \&before/
 * @mutant s/0x61u, before/0x61u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_depth_to(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x017B2Cu, call, "sor1_boss_depth_to", 0u)
