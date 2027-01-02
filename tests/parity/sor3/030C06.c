/*
 * @try A0+7E.b=0..7 A0+1E.b=0 A0+58.b=0
 * @mutant & 3u => & 7u
 * @mutant 0x3Fu => 0x3Eu
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(030C06) {
    sor3_start_30c06(in->a[0]);
    return true;
}
