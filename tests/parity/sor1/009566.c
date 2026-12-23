/*
 * $009566 sor1_enemies_end: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 01 --set8 FFB911 07
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 01 --set8 FFB911 07 --set8 FFB901 01
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 01 --set8 FFB911 07 --set8 FFB901 02
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 01 --set8 FFB911 07 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 01 --set8 FFB911 07 --set8 FFB900 08
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB904 00 --set8 FFB905 00 --set8 FFB906 00 --set8 FFB907 01 --set8 FFB911 07 --set8 FFB900 2B
 * @sweep FFFF00 0 0 --set8 FFC880 20 --set8 FFC881 00 --set8 FFC884 01 --set8 FFC885 00 --set8 FFC886 00 --set8 FFC887 00
 * @sweep FFFF00 0 0 --set8 FFC900 01
 * @sweep FFFF00 0 0 --set8 FFC900 00
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 01 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 01 --set8 FFD280 01 --set8 FFD300 01 --set8 FFD380 01 --set8 FFD400 01
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 01 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 01 --set8 FFD280 01 --set8 FFD300 01 --set8 FFD380 01 --set8 FFD400 01 --set8 FFD480 01 --set8 FFC901 55
 * @mutant s/(enemy + 1u) \& 1u/(enemy + 1u) \& 3u/
 * @mutant s/ || sor1_r32(enemy + 4u) == 0u/ || sor1_r16(enemy + 4u) == 0u/
 * @mutant s/if (sor1_not_enemy(type)) continue;//
 * @mutant s/0x11u) \& 3u/0x11u) \& 7u/
 * @mutant s/0x0400u);/0x0300u);/
 * @mutant s/enemy < 0xFFC900u/enemy < 0xFFC880u/
 * @mutant s/object < 0xFFD500u/object < 0xFFD480u/
 * @mutant s/0x2900u);/0x2901u);/
 * @mutant s/0xFFE002u/0xFFE004u/
 * @mutant s/0x32u, 0xFFFFu/0x32u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_enemies_end();
    return true;
}

SOR1_PARITY_ENTRY(0x009566u, call, "sor1_enemies_end", 0u)
