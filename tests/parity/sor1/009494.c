/*
 * $009494 sor1_enemies_throw: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 01 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 02 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 00 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 01 --set8 FFB90F 00 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 00 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 08 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 80 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 40 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 06 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 07 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC B9 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C B9 --set8 FFB84D 80 --set8 FFB8CC BA --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 05 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 06 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 07 --set8 FFFA53 00 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB931 00 --set8 FFB91C 00 --set8 FFB91D 00 --set8 FFB924 00 --set8 FFB925 00 --set8 FFB90A 55 --set8 FFB90B 55 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB94A 33
 * @sweep FFFF00 0 0 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFFF03 00 --set8 FFFA53 00 --set8 FFC880 20 --set8 FFC881 00 --set8 FFC88E 00 --set8 FFC88F 01 --set8 FFC8C8 00 --set8 FFC8B0 01 --set8 FFC8B1 00 --set8 FFC89C 00 --set8 FFC89D 00 --set8 FFC8A4 00 --set8 FFC8A5 00 --set8 FFC88A 55 --set8 FFC88B 55 --set8 FFC888 00 --set8 FFC889 00 --set8 FFC8CA 33
 * @mutant s/0xFFFA53u, 3u/0xFFFA53u, 2u/
 * @mutant s/(enemy + 1u) \& 1u/(enemy + 1u) \& 3u/
 * @mutant s/(enemy + 1u) \& 1u) != 0u/(enemy + 1u) \& 1u) != 2u \&\& false/
 * @mutant s/ || sor1_r16(enemy + 0x0Eu) == 0u//
 * @mutant s/sor1_not_enemy(type) || //
 * @mutant s/\& 0x80u) != 0u || sor1_r8(enemy/\& 0xC0u) != 0u || sor1_r8(enemy/
 * @mutant s/ || sor1_r8(enemy + 0x30u) == 6u//
 * @mutant s/== held || /== 1u || /
 * @mutant s/== held_2/== 1u/
 * @mutant s/>= 6u;/> 6u;/
 * @mutant s/>= 6u;/>= 5u;/
 * @mutant s/0x0301u/0x0300u/
 * @mutant s/0x4Au, 0u/0x4Au, 1u/
 * @mutant s/0xFFF9u/0xFFF8u/
 * @mutant s/| 4u);/| 2u);/
 * @mutant s/0x0Au, 0u/0x0Au, 1u/
 * @mutant s/left ? 4u : 6u/left ? 6u : 4u/
 * @mutant s/0xFFFCu : 4u/4u : 4u/
 * @mutant s/enemy < 0xFFC900u/enemy < 0xFFC880u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_enemies_throw();
    return true;
}

SOR1_PARITY_ENTRY(0x009494u, call, "sor1_enemies_throw", 0u)
