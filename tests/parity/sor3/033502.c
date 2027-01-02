/*
 * @try A2.l=FF0000..FF007E/2
 * @try D1.l=40600003
 * @mutant block += 2u => block += 4u
 * @mutant 0x7FFu => 0x3FFu
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(033502) {
    sor3_line_blocks(in->d[1], in->a[2], in->a[6]);
    return true;
}
