/*
 * @returns D7
 * @try D7.w=0..F800/800
 * @try D7.w=? x8
 * @mutant 0x0400u => 0x0401u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(004526) {
    return sor3_wave_004526((uint16_t)in->d[7]) == (int32_t)ref->end.d[7];
}
