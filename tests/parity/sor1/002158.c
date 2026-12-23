/*
 * $002158 sor1_state_jump_armed: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 2E --set8 FFB854 00 --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 3C --set8 FFB854 04 --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 26 --set8 FFB854 00 --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 10 --set8 FFB854 04 --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 11 --set8 FFB854 08 --set8 FFB809 2A --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 11 --set8 FFB854 00 --set8 FFB809 2A --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 10 --set8 FFB854 0C --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFB830 10 --set8 FFB854 04 --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 01 --set8 FFB830 12 --set8 FFB854 08 --set8 FFB809 28 --set8 FFB858 00 --set8 FFB860 00 --setreg A0 FFFFB800
 * @mutant /void jump_way/,/^}/s/pad \& 4u/pad \& 8u/
 * @mutant /void jump_way/,/^}/s/pad \& 8u/pad \& 1u/
 * @mutant /void jump_way/,/^}/s/state | 1u/state/
 * @mutant /void jump_way/,/^}/s/side | 2u/side/
 * @mutant /void jump_way/,/^}/s/state \& 0xFEu/state/
 * @mutant /void jump_way/,/^}/s/side \& 0xFDu/side/
 * @mutant /void jump_way/,/^}/s/0xFFFD0000u/0xFFFE0000u/
 * @mutant /void jump_way/,/^}/s/0x00030000u/0x00020000u/
 * @mutant /sor1_state_jump_armed(uint32_t player/,/^}/s/0x0Du/0x0Cu/
 * @mutant /sor1_state_jump_armed(uint32_t player/,/^}/s/    sor1_jump_speed(player);//
 * @mutant /sor1_state_jump_armed(uint32_t player/,/^}/s/sor1_state_go(/sor1_state_set_kept(/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_jump_armed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002158u, call, "sor1_state_jump_armed", 0u)
