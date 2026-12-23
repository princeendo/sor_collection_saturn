/*
 * $013CFA sor1_make_36_37: the object A0. No result. When all or all but one of the 32 objects are in use, both or the second are not made.
 *
 * @sweep FFFF00 0 0 --set8 FFD90A 06 --set8 FFD95A 04 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD90A 06 --set8 FFD95A 04 --set8 FFD909 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD90A 06 --set8 FFD95A 06 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD90A 05 --set8 FFD95A 04 --set8 FFD909 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD90A 0C --set8 FFD95A 0B --set8 FFD909 02 --setreg A0 FFFFD900
 * @sweep FFB900 256 256 --set8 FFB980 01 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFBC00 01 --set8 FFBC80 01 --set8 FFBD00 01 --set8 FFBD80 01 --set8 FFBE00 01 --set8 FFBE80 01 --set8 FFBF00 01 --set8 FFBF80 01 --set8 FFC000 01 --set8 FFC080 01 --set8 FFC100 01 --set8 FFC180 01 --set8 FFC200 01 --set8 FFC280 01 --set8 FFC300 01 --set8 FFC380 01 --set8 FFC400 01 --set8 FFC480 01 --set8 FFC500 01 --set8 FFC580 01 --set8 FFC600 01 --set8 FFC680 01 --set8 FFC700 01 --set8 FFC780 01 --set8 FFC800 01 --set8 FFC880 01 --set8 FFB90A 1A --setreg A0 FFFFB900
 * @sweep FFB900 256 256 --set8 FFB980 01 --set8 FFBA00 00 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFBC00 01 --set8 FFBC80 01 --set8 FFBD00 01 --set8 FFBD80 01 --set8 FFBE00 01 --set8 FFBE80 01 --set8 FFBF00 01 --set8 FFBF80 01 --set8 FFC000 01 --set8 FFC080 01 --set8 FFC100 01 --set8 FFC180 01 --set8 FFC200 01 --set8 FFC280 01 --set8 FFC300 01 --set8 FFC380 01 --set8 FFC400 01 --set8 FFC480 01 --set8 FFC500 01 --set8 FFC580 01 --set8 FFC600 01 --set8 FFC680 01 --set8 FFC700 01 --set8 FFC780 01 --set8 FFC800 01 --set8 FFC880 01 --set8 FFB90A 1A --setreg A0 FFFFB900
 * @mutant s/frame == sor1_r8(object + 0x5Au)) return/false) return/
 * @mutant s/0x5Au, frame/0x5Au, 0u/
 * @mutant s/(frame \& 1u) != 0u ||/false ||/
 * @mutant s/made, 0x36u/made, 0x35u/
 * @mutant s/made, 0x37u/made, 0x38u/
 * @mutant s/0x58u, frame >> 1/0x58u, frame/
 * @mutant s/7u - (frame >> 1)/8u - (frame >> 1)/
 * @mutant s/if (left) sor1_w8(made/if (!left) sor1_w8(made/
 * @mutant s/if (!left) sor1_w8(made/if (left) sor1_w8(made/
 * @mutant s/i < 0x1Cu; i += 4u) sor1_w32(made/i < 0x18u; i += 4u) sor1_w32(made/
 * @mutant s/if (!sor1_enemy_free(\&made)) return;/(void)sor1_enemy_free(\&made);/
 * @mutant s/|| !sor1_enemy_free(\&made)) return;/|| (sor1_enemy_free(\&made), false)) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_make_36_37(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x013CFAu, call, "sor1_make_36_37", 0u)
