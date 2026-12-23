/*
 * $002BA8 sor1_hold_blow: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 EF --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 EF --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 62 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 20 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 04 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 08 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 04 --set8 FFB830 61 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 08 --set8 FFB830 61 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 0C --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 0C --set8 FFB830 61 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 20 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 04 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 00 --set8 FFB854 04 --set8 FFB830 60 --set8 FFFA43 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 02 --set8 FFB854 08 --set8 FFB830 61 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 20 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 02 --set8 FFB854 04 --set8 FFB830 60 --set8 FFFA43 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 02 --set8 FFB854 04 --set8 FFB830 60 --set8 FFFA43 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 00 --set8 FFB850 01 --set8 FFB854 04 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 69 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 6A --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 6B --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 6C --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 6D --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 6E --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 40 --set8 FFB861 6F --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB97D 77 --set8 FFB900 01 --set8 FFB858 00 --set8 FFB861 6A --set8 FFB850 00 --set8 FFB854 00 --set8 FFB830 60 --set8 FFFA43 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 30 61 --set8 4C B9 --set8 4D 00 --set8 50 00 --set8 54 00 --set8 55 10 --set8 58 00 --set8 61 00 --set8 FFB900 20 --set8 FFFA43 00
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x10u) == 0u/0x10u) != 0u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x60u);/0x62u);/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/== 1u/== 2u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/pad & 4u) != 0u ? side == 0u/pad \& 4u) != 0u ? side != 0u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/pad != 0u && //
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/    sor1_player_cry(player);//
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/safe ? 6u : 7u/safe ? 7u : 6u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x50u) == 2u/0x50u) == 1u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/if (safe)/if (!safe)/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x7Du, 9u/0x7Du, 8u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x64u/0x66u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x62u : 0x63u/0x63u : 0x62u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/state = 0x6Au/state = 0x6Cu/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/hit = 8u/hit = 9u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/flags | 0x40u/flags/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/flags & 0x40u) != 0u && /flags \& 0x40u) == 0u \&\& /
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/last >= 0x6Au/last > 0x6Au/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/last < 0x6Eu/last <= 0x6Eu/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/last + 2u/last + 1u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/>= 0x6Eu) hit/> 0x6Eu) hit/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/hit = 12u/hit = 13u/
 * @mutant /sor1_hold_blow(uint32_t player/,/^}/s/0x61u, state/0x61u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_hold_blow(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x002BA8u, call, "sor1_hold_blow", 0u)
