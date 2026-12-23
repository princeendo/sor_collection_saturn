/*
 * $002B20 sor1_state_2b20: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80A 04 --set8 FFB80D 09 --set8 FFB830 72 --set8 FFB858 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 03 --set8 FFB80D 09 --set8 FFB830 72 --set8 FFB858 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 05 --set8 FFB80D 09 --set8 FFB830 72 --set8 FFB858 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 04 --set8 FFB80D 09 --set8 FFB830 73 --set8 FFB858 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 03 --set8 FFB80D 01 --set8 FFB830 72 --set8 FFB858 00 --set8 FFB84B 00 --setreg A0 FFFFB800
 * @mutant /sor1_state_2b20(uint32_t player/,/^}/s/    sor1_frame_step(player);//
 * @mutant /sor1_state_2b20(uint32_t player/,/^}/s/!= 4u/!= 3u/
 * @mutant /sor1_state_2b20(uint32_t player/,/^}/s/    sor1_flag_start(player);//
 * @mutant /sor1_state_2b20(uint32_t player/,/^}/s/0x74u/0x76u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_2b20(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002B20u, call, "sor1_state_2b20", 0u)
