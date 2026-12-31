/*
 * @try A3.l=FFFFDF00..FFFFE100/100 FFFF24.b=2..3 FFFF2A.b=2..3
 * @returns Z
 * @mutant == 3u => == 2u
 * @mutant == 0xDF00u => == 0xE000u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(02554C) {
    return sor3_player_kind3(in->a[3]) == sor3_flag(ref, 'Z');
}
