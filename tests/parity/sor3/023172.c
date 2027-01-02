/*
 * No route ran it in Japan, where $02E284 calls it.
 * @returns C
 * @try from 0230E6 A3.l=FFFFEB80 A0+6C.b=10 A0+6D.b=34 D1.w=23..25
 * @try from 0230E6 A3.l=FFFFEB80 A0+6C.b=70 A0+6D.b=68 D1.w=F..10
 * @try from 0230E6 A3.l=FFFFEB80 A0+6C.b=5 A0+6D.b=80..90/10 D1.w=7F..80
 * @mutant > (int8_t)most => >= (int8_t)now
 * @mutant sor3_w16(item + 0x0Cu, 0u); =>
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(023172) {
    sor3_item_taken_23172(in->a[0], (uint16_t)in->d[1], in->a[3]);
    return sor3_flag(ref, 'C');
}
