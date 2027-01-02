/*
 * @try FF8829.b=0..1 D5.w=0..7FFF/1111
 * @try D1.l=40000003 D5.w=1
 * @try D1.l=6F7E0003 D5.w=1
 * @mutant 0xEFFFFFFFu => 0xFFFFFFFFu
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0334D2) {
    sor3_column_fill(in->d[1], (uint16_t)in->d[5]);
    return true;
}
