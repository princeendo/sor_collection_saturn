/*
 * $003010 sor1_jump_begin_armed: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 20 --set8 FFB830 02 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 20 --set8 FFB830 03 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 DF --set8 FFB830 02 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @mutant /sor1_jump_begin_armed(uint32_t player/,/^}/s/0x20u/0x40u/
 * @mutant /sor1_jump_begin_armed(uint32_t player/,/^}/s/0xA0u/0xA1u/
 * @mutant /sor1_jump_begin_armed(uint32_t player/,/^}/s/0x3Cu);/0x12u);/
 * @mutant /sor1_jump_begin_armed(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_jump_begin_armed(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x003010u, call, "sor1_jump_begin_armed", 0u)
