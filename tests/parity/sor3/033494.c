/*
 * @try FF8829.b=0..1 D5.w=0..7FFF/1111
 * @try D1.l=40000003 D5.w=1
 * @try D1.l=60FE0003 D5.w=1
 * @mutant i < 41u => i < 40u
 * @mutant 0xFF80FFFFu => 0xFF00FFFFu
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(033494) {
    sor3_line_fill(in->d[1], (uint16_t)in->d[5]);
    return true;
}
