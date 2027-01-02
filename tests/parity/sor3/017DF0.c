/*
 * @returns A5
 * @try A2.w=E100..E700/100
 * @try A2.w=E000
 * @try A2.w=? x4
 * @mutant >> 2 => >> 1
 * @mutant (uint16_t)(part - 0xE100u) => (uint16_t)(part - 0xE000u)
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(017DF0) {
    return sor3_part_record(in->a[2]) == ref->end.a[5];
}
