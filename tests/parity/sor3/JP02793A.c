/*
 * @try A0+70.w=EE00 FFEE00.w=0..E
 * @try A0+70.w=EE00 FFEE00.w=7FFF..8000
 * @mutant if (!follows(part)) return; =>
 * @mutant + 0x80u => + 8u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP02793A) {
    sor3_jp_part_follow(in->a[0]);
    return true;
}
