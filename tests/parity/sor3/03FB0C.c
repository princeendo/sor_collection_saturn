/*
 * @returns A1 D0 D1
 * No capture. The only caller ($03F8E4) goes on with A1 as it is left, and with D0 and D1 as they were.
 *
 * @try from 03B8DC A1.l=FF8E62..FF8E64/2 D0.w=? D1.l=4 x4
 * @try from 03B8DC A1.l=FF9080 D0.w=1234 D1.w=FFFC
 * @mutant < 8u => < 7u
 * @mutant (int16_t)step => step
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03FB0C) {
    return sor3_words_03FB0C(in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[1]) == ref->end.a[1] &&
           ref->end.d[0] == in->d[0] && ref->end.d[1] == in->d[1];
}
