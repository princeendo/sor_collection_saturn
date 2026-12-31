/*
 * @returns D1
 * @try D0.w=?
 * @mutant 0x3FFFu => 0x1FFFu
 * @mutant >> 14 => >> 13
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(030F5A) {
    return sor3_vram_at((uint16_t)in->d[0]) == ref->end.d[1];
}
