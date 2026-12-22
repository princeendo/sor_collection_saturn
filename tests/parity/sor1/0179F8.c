/*
 * $0179F8 sor1_boss_target_safe: the boss A0, its target A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84B 00 --set8 FFB830 00 --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 02 --set8 FFB84B 00 --set8 FFB830 00 --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84B 02 --set8 FFB830 00 --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84B 00 --set8 FFB830 59 --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84B 00 --set8 FFB830 5A --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84B 00 --set8 FFB830 5F --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB859 00 --set8 FFB84B 00 --set8 FFB830 60 --set8 FFB977 05 --setreg A0 FFFFB900 --setreg A1 FFFFB800
 * @mutant s/state >= 0x5Au/state > 0x5Au/
 * @mutant s/state <= 0x5Fu/state < 0x5Fu/
 * @mutant s/0x59u) | sor1_r8(target + 0x4Bu)/0x59u)/
 * @mutant s/sor1_r8(target + 0x59u) | //
 * @mutant s/safe ? 1u : 0u/safe ? 1u : 2u/
 * @mutant s/state >= 0x5Au \&\& //
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_boss_target_safe(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0179F8u, call, "sor1_boss_target_safe", 0u)
