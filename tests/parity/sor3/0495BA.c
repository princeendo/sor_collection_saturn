/*
 * @try A2+6C.b=33..35 A2+8A.w=0..FFFF/FFFF
 * @try A2+6C.b=67..69
 * @try A2+6C.b=0..1
 * @try A2+6C.b=FE..FF
 * @mutant health > => health >=
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(0495BA) {
    (void)ref;
    sor3_health_lives_0495BA(in->a[2]);
    return true;
}
