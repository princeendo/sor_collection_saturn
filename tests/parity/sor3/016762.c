/*
 * @try A0+D2.w=0..7
 * @mutant 8u * sor3_r16 => 4u * sor3_r16
 * @mutant 0xBCu => 0x4Cu
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016762) {
    sor3_foe_aim_16762(in->a[0]);
    return true;
}
