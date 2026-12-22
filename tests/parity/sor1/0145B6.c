/*
 * $0145B6 sor1_find_30: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB952 12 --set8 FFB953 34 --set8 FFB900 30 --set8 FFB980 2F --set8 FFBA00 2F --set8 FFBA80 2F --set8 FFBB00 2F --set8 FFBB80 2F --set8 FFBC00 2F --set8 FFBC80 2F --set8 FFBD00 2F --set8 FFBD80 2F --set8 FFBE00 2F --set8 FFBE80 2F --set8 FFBF00 2F --set8 FFBF80 2F --set8 FFC000 2F --set8 FFC080 2F --set8 FFC100 2F --set8 FFC180 2F --set8 FFC200 2F --set8 FFC280 2F --set8 FFC300 2F --set8 FFC380 2F --set8 FFC400 2F --set8 FFC480 2F --set8 FFC500 2F --set8 FFC580 2F --set8 FFC600 2F --set8 FFC680 2F --set8 FFC700 2F --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFB952 12 --set8 FFB953 34 --set8 FFB900 30 --set8 FFB980 2F --set8 FFBA00 30 --set8 FFBA80 2F --set8 FFBB00 2F --set8 FFBB80 2F --set8 FFBC00 2F --set8 FFBC80 2F --set8 FFBD00 2F --set8 FFBD80 2F --set8 FFBE00 2F --set8 FFBE80 2F --set8 FFBF00 2F --set8 FFBF80 2F --set8 FFC000 2F --set8 FFC080 2F --set8 FFC100 2F --set8 FFC180 2F --set8 FFC200 2F --set8 FFC280 2F --set8 FFC300 2F --set8 FFC380 2F --set8 FFC400 2F --set8 FFC480 2F --set8 FFC500 2F --set8 FFC580 2F --set8 FFC600 2F --set8 FFC680 2F --set8 FFC700 2F --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFBA52 12 --set8 FFBA53 34 --set8 FFB900 30 --set8 FFB980 2F --set8 FFBA00 30 --set8 FFBA80 2F --set8 FFBB00 2F --set8 FFBB80 2F --set8 FFBC00 2F --set8 FFBC80 2F --set8 FFBD00 2F --set8 FFBD80 2F --set8 FFBE00 2F --set8 FFBE80 2F --set8 FFBF00 2F --set8 FFBF80 2F --set8 FFC000 2F --set8 FFC080 2F --set8 FFC100 2F --set8 FFC180 2F --set8 FFC200 2F --set8 FFC280 2F --set8 FFC300 2F --set8 FFC380 2F --set8 FFC400 2F --set8 FFC480 2F --set8 FFC500 2F --set8 FFC580 2F --set8 FFC600 2F --set8 FFC680 2F --set8 FFC700 2F --setreg A0 FFFFBA00
 * @sweep FFFF00 0 0 --set8 FFB9D2 12 --set8 FFB9D3 34 --set8 FFB900 2F --set8 FFB980 30 --set8 FFBA00 2F --set8 FFBA80 2F --set8 FFBB00 2F --set8 FFBB80 2F --set8 FFBC00 2F --set8 FFBC80 2F --set8 FFBD00 2F --set8 FFBD80 2F --set8 FFBE00 2F --set8 FFBE80 2F --set8 FFBF00 2F --set8 FFBF80 2F --set8 FFC000 2F --set8 FFC080 2F --set8 FFC100 2F --set8 FFC180 2F --set8 FFC200 2F --set8 FFC280 2F --set8 FFC300 2F --set8 FFC380 2F --set8 FFC400 2F --set8 FFC480 2F --set8 FFC500 2F --set8 FFC580 2F --set8 FFC600 2F --set8 FFC680 2F --set8 FFC700 2F --set8 FFC880 30 --setreg A0 FFFFB980
 * @sweep FFFF00 0 0 --set8 FFB9D2 12 --set8 FFB9D3 34 --set8 FFB900 2F --set8 FFB980 30 --set8 FFBA00 30 --set8 FFBA80 2F --set8 FFBB00 30 --set8 FFBB80 2F --set8 FFBC00 2F --set8 FFBC80 2F --set8 FFBD00 2F --set8 FFBD80 2F --set8 FFBE00 2F --set8 FFBE80 2F --set8 FFBF00 2F --set8 FFBF80 2F --set8 FFC000 2F --set8 FFC080 2F --set8 FFC100 2F --set8 FFC180 2F --set8 FFC200 2F --set8 FFC280 2F --set8 FFC300 2F --set8 FFC380 2F --set8 FFC400 2F --set8 FFC480 2F --set8 FFC500 2F --set8 FFC580 2F --set8 FFC600 2F --set8 FFC680 2F --set8 FFC700 2F --setreg A0 FFFFB980
 * @mutant s/at = 0xB900u/at = 0xB980u/
 * @mutant s/at < 0xC900u/at < 0xC880u/
 * @mutant s/== 0x30u \&\&/== 0x31u \&\&/
 * @mutant s/ \&\& at != (object \& 0xFFFFu)//
 * @mutant s/ \&\& found == 0u//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_find_30(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0145B6u, call, "sor1_find_30", 0u)
