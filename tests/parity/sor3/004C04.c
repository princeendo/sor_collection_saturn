/*
 * @try A0+64.w=0..1
 * @try A0+64.w=8000
 * @mutant 0u - sor3_r16 => 1u + sor3_r16
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(004C04) {
    sor3_letter_leave(in->a[0]);
    return true;
}
