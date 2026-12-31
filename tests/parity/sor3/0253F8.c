/*
 * @try A3+40.w=0..180 FFF710.w=10
 * @returns C
 * @mutant <= -8 => < -8
 * @mutant > 0x148 => >= 0x148
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0253F8) {
    return sor3_off_screen(in->a[3]) == sor3_flag(ref, 'C');
}
