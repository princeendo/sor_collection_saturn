/*
 * @try FF8853.b=3E..47
 * @try FF8853.b=78..82
 * @try FF8853.b=FF
 * @mutant < 0x40u => <= 0x40u
 * @mutant > 0x80u => >= 0x80u
 * @mutant & 4u) >> 1 => & 2u)
 * @mutant 0x000Eu => 0x00E0u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(04009E) {
    (void)in, (void)ref;
    sor3_stage_colour_04009E();
    return true;
}
