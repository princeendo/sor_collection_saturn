/*
 * @try A0+5C.w=0..1 A0+58.b=FF A0+1E.b=FF
 * @try A0+5C.w=8000 A0+A2.l=FFFFE200 A0+94.l=? A0+98.l=? A0+9C.l=? FFE240.w=? FFE244.w=? FFE20E.w=0..1 A0+E.w=FFFE..FFFF
 * @mutant i / 2u => i
 * @mutant list + 4u, => list + 2u,
 */
#include "sor3_b015.h"
#include "sor3_spec.h"

SOR3_SPEC(02CE60) {
    sor3_shadow_follow_2ce60(in->a[0]);
    return true;
}
