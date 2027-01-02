/*
 * @try FF88EA.w=0..1FF/1FF FF88F4.w=FF..100
 * @try FF88EA.w=3FFF..4000 FF88F4.w=8000
 * @mutant 0x6Cu, (sor3_r16(0xFF88EA) >> 6) => 0x6Cu, (sor3_r16(0xFF88EA) >> 7)
 * @mutant 0xFF88F4 => 0xFF88EA
 * @mutant 0x21u => 0x20u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03EBBC) {
    (void)ref;
    sor3_scenery_03EBBC(in->a[1]);
    return true;
}
