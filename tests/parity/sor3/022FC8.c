/*
 * @returns D0.w
 * @try FFF60E.w=0..3
 * @try FFF60E.w=3FFF..C000/4001
 * @try FFF60E.w=? x8
 * @mutant >> 14 => >> 15
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022FC8) {
    return sor3_random_word_22fc8() == (uint16_t)ref->end.d[0];
}
