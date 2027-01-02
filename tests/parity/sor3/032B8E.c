/*
 * @returns D0.w
 * @try FF88EE.b=0..1 FFFB04.w=0..7 FFFB02.w=0..1
 * @mutant 16u * sor3 => 8u * sor3
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(032B8E) {
    const uint16_t place = sor3_start_place();
    return sor3_r8(0xFF88EE) == 0u || place == (uint16_t)ref->end.d[0];
}
