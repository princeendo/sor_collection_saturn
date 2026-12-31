/*
 * @try FFE000.w=0..60 FFE05C.w=0..1
 * @try FFE000.w=8000 FFE05C.w=0
 * @returns C
 * @mutant >= 0x58 => > 0x58
 * @mutant <= 0x0A => < 0x0A
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(026E1C) {
    return sor3_other_away() == sor3_flag(ref, 'C');
}
