/*
 * $0023D6 sor1_state_to_frame_4: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80A 04 --set8 FFB80D 02 --set8 FFB830 20 --set8 FFB851 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 03 --set8 FFB80D 02 --set8 FFB830 20 --set8 FFB851 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 05 --set8 FFB80D 02 --set8 FFB830 20 --set8 FFB851 00 --setreg A0 FFFFB800
 * @mutant s/^    sor1_frame_step(player);$/    (void)player;/
 * @mutant s/!= 4u) return/< 4u) return/
 * @mutant s/0x30u) + 8u)/0x30u) + 6u)/
 * @mutant s/0x0Du, 2u/0x0Du, 1u/
 * @mutant s/0x0Au, 3u/0x0Au, 4u/
 * @mutant s/0x51u, 1u/0x51u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_to_frame_4(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0023D6u, call, "sor1_state_to_frame_4", 0u)
