/*
 * @try A1+1E.b=30 A1+84.w=1234
 * @try A1+1E.b=30 A1+84.w=FEDC
 * @try A1+1E.b=50 A1+87.b=0..2/2 A1+88.b=1..3
 * @try A1+1E.b=70 A1+87.b=2 A1+88.b=1
 * @try A1+1E.b=40..70/10
 * @mutant 0x10u) == 0u => 0x10u) != 0u
 * @mutant - 1) * 16u => - 0) * 16u
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(010006) {
    sor3_player_tiles(in->a[1], in->d[7]);
    return true;
}
