/*
 * @try D0.w=? x3
 * @mutant i < 0x80u => i < 0x60u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03A30C) {
    sor3_lines_add(in->a[1], (uint16_t)in->d[0]);
    return true;
}
