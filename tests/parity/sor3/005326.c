/*
 * @try FFFB04.w=0..7 FFFF08.w=0..8/8
 * @try FFFB04.w=1 FFFF08.w=0..8/2
 * @mutant 10u * => 8u *
 * @mutant (row & 0xFFFF0000u) | =>
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(005326) {
    sor3_bonus_time(in->a[0]);
    return true;
}
