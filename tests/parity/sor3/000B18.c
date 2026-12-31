/*
 * @interrupt
 * @try from 000BDE A7+0.w=2700 FFF527.b=0..1 FFF698.l=1
 * @mutant sor3_w8(0xFFF527, 0u); => 
 * @mutant 0xFFF698 => 0xFFF69C
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(000B18) {
    sor3_hblank();
    return true;
}
