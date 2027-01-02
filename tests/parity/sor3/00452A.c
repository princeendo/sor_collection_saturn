/*
 * @returns D7
 * @try D7.w=0..FF8/108
 * @try D7.w=3F7..408/1
 * @try D7.w=7F7..808/1
 * @try D7.w=BF7..C08/1
 * @try D7.l=? x8
 * @mutant 0x80u) != 0u => 0x40u) != 0u
 * @mutant ? ~step => ? 0u - step
 * @mutant ? -size => ? size
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(00452A) {
    return (uint32_t)sor3_wave((uint16_t)in->d[7]) == ref->end.d[7];
}
