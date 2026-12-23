/*
 * $002198 sor1_air_blow: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB80A 03 --set8 FFB80D 02 --set8 FFB859 00 --set8 FFB84F 03 --set8 FFB87C 00 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB80A 02 --set8 FFB80D 02 --set8 FFB859 00 --set8 FFB84F 03 --set8 FFB87C 00 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 00 --set8 FFB80A 03 --set8 FFB80D 02 --set8 FFB859 00 --set8 FFB84F 03 --set8 FFB87C 00 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --set8 FFB80A 01 --set8 FFB80D 02 --set8 FFB859 00 --set8 FFB84F 03 --set8 FFB87C 00 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 00 --set8 FFB80A 01 --set8 FFB80D 02 --set8 FFB859 80 --set8 FFB84F 03 --set8 FFB87C 00 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB80A 03 --set8 FFB80D 02 --set8 FFB859 00 --set8 FFB84F 03 --set8 FFB87C 02 --set8 FFB824 00 --set8 FFB825 01 --set8 FFB826 00 --set8 FFB827 00 --setreg A0 FFFFB800
 * @mutant s/if (sor1_blow_holds(player)) return;/(void)sor1_blow_holds(player);/
 * @mutant s/^    sor1_gravity_slow_fall(player);$//
 * @mutant s/0x50u) == 2u \&\&/0x50u) == 1u \&\&/
 * @mutant s/0x0Au) != 3u) sor1_frame_step/0x0Au) != 2u) sor1_frame_step/
 * @mutant s/== 2u \&\& sor1/== 2u || sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_air_blow(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002198u, call, "sor1_air_blow", 0u)
