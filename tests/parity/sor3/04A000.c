/*
 * @returns A5
 * @try D6.w=0..2 D4.w=FFC0..FFFF/3F
 * @try D7.l=5FFF0003 D6.w=1
 * @try D7.l=7F800002 D6.w=1
 * @mutant 0x5FFF0003u => 0x7FFF0003u
 * @mutant control += 2u => control += 4u
 * @mutant i <= count => i < count
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A000) {
    return sor3_text_line_04A000(in->a[5], in->d[7], (uint16_t)in->d[4], (uint16_t)in->d[6]) == ref->end.a[5];
}
