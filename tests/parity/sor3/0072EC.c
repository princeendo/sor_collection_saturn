/*
 * @try from 00E080 D4.w=? x4
 * @try from 00E080 D4.w=3FFF..4001
 * @try from 00E080 D4.w=FFFF
 * @mutant & 0x3FFFu => & 0x1FFFu
 * @mutant >> 14, 4u => >> 15, 4u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(0072EC) {
    (void)ref;
    sor3_vram_go((uint16_t)in->d[4]);
    return true;
}
