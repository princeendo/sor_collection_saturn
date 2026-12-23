/*
 * $0026B0 sor1_state_26b0: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB87D 05 --set8 FFB80A 03 --set8 FFB80D 09 --set8 FFB830 76 --set8 FFB858 00 --set8 FFB862 00 --set8 FFB84C B9 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87D 00 --set8 FFB80A 03 --set8 FFB80D 09 --set8 FFB830 76 --set8 FFB858 00 --set8 FFB862 00 --set8 FFB84C B9 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87D 04 --set8 FFB80A 02 --set8 FFB80D 09 --set8 FFB830 76 --set8 FFB858 00 --set8 FFB862 00 --set8 FFB84C B9 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87D 00 --set8 FFB80A 03 --set8 FFB80D 09 --set8 FFB830 77 --set8 FFB858 00 --set8 FFB862 00 --set8 FFB84C B9 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87D 05 --set8 FFB80A 00 --set8 FFB80D 01 --set8 FFB830 77 --set8 FFB858 00 --set8 FFB862 00 --set8 FFB84C B9 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87D 00 --set8 FFB80A 02 --set8 FFB80D 01 --set8 FFB830 76 --set8 FFB858 00 --set8 FFB862 00 --set8 FFB84C B9 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/== 5u/== 4u/
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/0x4Cu, 0u/0x4Cu, 1u/
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/player, 2u/player, 4u/
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/    sor1_frame_step(player);//
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/!= 3u/!= 2u/
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/| 0x80u/| 0u/
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/0x62u, 8u/0x62u, 9u/
 * @mutant /sor1_state_26b0(uint32_t player/,/^}/s/0x7Au/0x78u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_26b0(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0026B0u, call, "sor1_state_26b0", 0u)
