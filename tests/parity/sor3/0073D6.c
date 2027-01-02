/*
 * @try D1.l=9..B
 * @try D1.l=62..64
 * @try D1.l=10005
 * @try D1.l=80000000
 * @mutant number > 99u => number >= 200u
 * @mutant = 99u; => = 98u;
 * @mutant 0x86C0u + number / 10u => 0x86C1u + number / 10u
 * @mutant 0x86C0u + number % 10u => 0x86C1u + number % 10u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(0073D6) {
    sor3_number_0073d6((uint16_t)in->d[4], in->d[1]);
    return true;
}
