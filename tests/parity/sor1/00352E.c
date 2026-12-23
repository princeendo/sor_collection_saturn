/*
 * $00352E sor1_player_hurt: the player A0, the amount D7; Z clear when no strength is left.
 *
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB84B FF --set8 FFB856 55 --setreg A0 FFFFB800 --setreg D7 10
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB84B FF --set8 FFB856 55 --setreg A0 FFFFB800 --setreg D7 F
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB84B FF --set8 FFB856 55 --setreg A0 FFFFB800 --setreg D7 11
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 50 --set8 FFB84B FF --set8 FFB856 55 --setreg A0 FFFFB800 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FFB832 00 --set8 FFB833 20 --set8 FFB84B FF --set8 FFB856 55 --setreg A0 FFFFB800 --setreg D7 8
 * @mutant s/0x56u, 0u/0x56u, 1u/
 * @mutant s/0xFBu/0xFFu/
 * @mutant s/0u - amount/amount/
 * @mutant s/0x32u) == 0u/0x32u) <= 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_player_hurt(in->a[0], (uint16_t)in->d[7]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00352Eu, call, "sor1_player_hurt", 0u)
