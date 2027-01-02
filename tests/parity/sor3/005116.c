/*
 * @try A0+40.l=10001 A0+44.l=200 A0+48.l=FFFFFF00 A0+80.l=FFFF A0+86.b=FE
 * @mutant at < player + 0x4Cu => at < player + 0x48u
 * @mutant | 1u => | 3u
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(005116) {
    sor3_bonus_add(in->a[0]);
    return true;
}
