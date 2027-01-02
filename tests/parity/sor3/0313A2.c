/*
 * @returns D0.w
 * @try D2.w=100 D3.w=1
 * @try D2.w=0..3F/7
 * @try D2.w=3F..42 D3.w=0
 * @try D2.w=3F..42 D3.w=3E..43
 * @try D2.w=7F..82 D3.w=40
 * @try D2.w=FFBF..FFFF/8 D3.w=FFC0
 * @mutant amount >= FULL => amount > FULL
 * @mutant from == 0u || from >= amount => from >= amount
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(0313A2) {
    return sor3_fade((uint16_t)in->d[2], (uint16_t)in->d[3]) == (uint16_t)ref->end.d[0];
}
