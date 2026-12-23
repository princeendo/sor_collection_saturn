/*
 * $002CA8 sor1_hold_broken: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB900 35 --set8 FFB930 0A --set8 FFB95C B8 --set8 FFB95D 00 --set8 FFB860 00 --set8 FFB830 60 --set8 FFB858 00 --set8 FFB937 FF --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB900 35 --set8 FFB930 0A --set8 FFB95C B8 --set8 FFB95D 00 --set8 FFB860 0A --set8 FFB830 61 --set8 FFB858 00 --set8 FFB937 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB900 35 --set8 FFB930 0A --set8 FFB95C B8 --set8 FFB95D 00 --set8 FFB860 00 --set8 FFB830 60 --set8 FFB858 00 --set8 FFB937 FD --setreg A0 FFFFB800
 * @mutant /void sor1_stand(/,/^}/s/!= 0u/== 0u/
 * @mutant /void sor1_stand(/,/^}/s/0x30u)/0x32u)/
 * @mutant /void sor1_stand(/,/^}/s/player, 2u/player, 4u/
 * @mutant /sor1_hold_broken(uint32_t player/,/^}/s/0xFDu/0xFFu/
 * @mutant /sor1_hold_broken(uint32_t player/,/^}/s/flags & 2u/flags \& 1u/
 * @mutant /sor1_hold_broken(uint32_t player/,/^}/s/0x4Cu, 0u/0x4Cu, 1u/
 * @mutant /sor1_hold_broken(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_hold_broken(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x002CA8u, call, "sor1_hold_broken", 0u)
