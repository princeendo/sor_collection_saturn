/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF A0+44.w=FFFF
 * @mutant 4u, 1u => 4u, 2u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02162C) {
    sor3_hit_wall_2162c(in->a[0]);
    return true;
}
