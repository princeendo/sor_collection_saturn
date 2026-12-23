/*
 * $002332 sor1_hold_throw: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 20 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 EF --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 67 --set8 FFFA43 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @mutant /sor1_hold_throw(uint32_t player/,/^}/s/0x10u) == 0u/0x10u) != 0u/
 * @mutant /sor1_hold_throw(uint32_t player/,/^}/s/== 1u/== 2u/
 * @mutant /sor1_hold_throw(uint32_t player/,/^}/s/0x7Du, 4u/0x7Du, 5u/
 * @mutant /sor1_hold_throw(uint32_t player/,/^}/s/0x68u/0x66u/
 * @mutant /sor1_hold_throw(uint32_t player/,/^}/s/    sor1_player_cry(player);//
 * @mutant /sor1_hold_throw(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_hold_throw(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x002332u, call, "sor1_hold_throw", 0u)
