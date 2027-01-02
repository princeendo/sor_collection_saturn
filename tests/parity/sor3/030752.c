/*
 * @try D1.w=0..1 A0+E.w=FFFE..FFFF
 * @try D1.l=FFFFFFFE
 * @mutant right & 1u => right & 3u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(030752) {
    sor3_look_way(in->a[0], in->d[1]);
    return true;
}
