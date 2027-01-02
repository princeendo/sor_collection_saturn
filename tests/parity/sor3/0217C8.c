/*
 * No route ran it. Its caller $0215FE (by its table of states) reads nothing of it.
 * @try from 021796 A0+E.w=7 A0+7E.b=0 A0+7C.b=3
 * @try from 021796 A0+58.b=FF A0+1E.b=FF
 * @mutant 8u => 9u
 * @mutant 4u => 5u
 * @mutant 0x0Au => 0x0Cu
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(0217C8) {
    sor3_wall_hit_217c8(in->a[0]);
    return true;
}
