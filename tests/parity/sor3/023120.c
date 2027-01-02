/*
 * @try A0+F.b=FE..FF D0.w=7..8
 * @try A0+F.b=1..2 D0.l=1FFFF
 * @mutant & 1u => & 3u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(023120) {
    sor3_part_frame_23120(in->a[0], in->a[2], (uint16_t)in->d[0]);
    return true;
}
