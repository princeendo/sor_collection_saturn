/*
 * $002000 sor1_state_air: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 59 80 --set8 7C 00 --set8 50 02 --set8 A 00 --set8 24 FF --set8 25 F0 --set8 26 00 --set8 27 00 --set8 D 01 --set8 4F 03
 * @sweep FFFF00 0 0 --set8 59 00 --set8 7C 02 --set8 50 02 --set8 A 00 --set8 24 FF --set8 25 F0 --set8 26 00 --set8 27 00 --set8 D 01 --set8 4F 03
 * @sweep FFFF00 0 0 --set8 59 00 --set8 7C 00 --set8 50 02 --set8 A 00 --set8 24 FF --set8 25 F0 --set8 26 00 --set8 27 00 --set8 D 01 --set8 4F 03
 * @sweep FFFF00 0 0 --set8 59 00 --set8 7C 00 --set8 50 02 --set8 A 03 --set8 24 FF --set8 25 F0 --set8 26 00 --set8 27 00 --set8 D 01 --set8 4F 03
 * @sweep FFFF00 0 0 --set8 59 00 --set8 7C 00 --set8 50 02 --set8 A 02 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 D 02 --set8 4F 03
 * @sweep FFFF00 0 0 --set8 59 00 --set8 7C 00 --set8 50 01 --set8 A 00 --set8 24 00 --set8 25 01 --set8 26 00 --set8 27 00 --set8 D 01 --set8 4F 03
 * @mutant s/if (sor1_blow_holds(player)) return;/(void)sor1_blow_holds(player);/
 * @mutant s/sor1_gravity_slow_fall(player)/sor1_gravity(player)/
 * @mutant s/0x50u) == 2u &&/0x50u) >= 1u \&\&/
 * @mutant s/!= 3u) sor1_frame/!= 2u) sor1_frame/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_air(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002000u, call, "sor1_state_air", 0u)
