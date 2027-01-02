/*
 * @try FF8852.w=0..FF/F
 * @try FF8852.w=FFFF
 * @mutant time >> 2 => time >> 1
 * @mutant 3u - i / 8u => 2u - i / 8u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0357C0) {
    sor3_lines_357c0();
    return true;
}
