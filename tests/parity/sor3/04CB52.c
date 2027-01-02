/*
 * @try D4.l=64 D6.l=0..3E7/21
 * @try D2.w=100
 * @try D4.l=64 D6.l=3E7 D2.w=40..7F/3F
 * @returns D5 D6
 * @mutant digit + cell => digit - cell
 * @mutant digit + cell => digit | cell
 * @mutant *rest >= unit => *rest > unit
 */
#include "sor3_b022.h"
#include "sor3_spec.h"

SOR3_SPEC(04CB52) {
    uint32_t rest = in->d[6];
    return sor3_score_digit(&rest, in->d[4], in->d[5], (uint16_t)in->d[2]) == ref->end.d[5] && rest == ref->end.d[6];
}
