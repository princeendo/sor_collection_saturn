/*
 * @try FF8807.b=0 FF8809.b=0..E/2
 * @try FF8807.b=6..8
 * @try FF8807.b=0 FF8809.b=0..E/2 FFFA40.w=E..F FFFA42.w=FFF0
 * @try FF8807.b=0 FF8809.b=8..E/2 FFFA7E.w=222 FFFAFE.w=222
 * @mutant STEP_B, 8u => STEP_B, 7u
 * @mutant == 0x10u) => == 0x12u)
 * @mutant == 0x0Eu : => != 0x0Eu :
 * @mutant now == sor3 => now != sor3
 * @mutant 0x40u; at < => 0x42u; at <
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03D18A) {
    (void)in, (void)ref;
    sor3_stage_fade_03D18A();
    return true;
}
