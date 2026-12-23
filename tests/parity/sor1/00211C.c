/*
 * $00211C sor1_state_air_frames: the player A0. No result. No route runs it: captured at $0039E8.
 *
 * @capture-at 0039E8
 * @sweep FFFF00 0 0 --set8 FFB80A 02 --set8 FFB80D 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 03 --set8 FFB80D 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 00 --set8 FFB80D 02 --setreg A0 FFFFB800
 * @mutant s/0x0Au) != 2u) sor1_frame_step(player);/0x0Au) != 1u) sor1_frame_step(player);/
 * @mutant s/^    if (sor1_r8(player + 0x0Au) != 2u) sor1_frame_step/    sor1_frame_step/
 * @mutant s/^    sor1_gravity(player);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_air_frames(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00211Cu, call, "sor1_state_air_frames", 0u)
