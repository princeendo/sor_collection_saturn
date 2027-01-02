/*
 * @try A1+1E.b=0..FF/FF
 * @mutant 0x1Eu, 4u => 0x1Eu, 2u
 * @mutant 0x98u => 0x18u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(048670) {
    (void)ref;
    sor3_screen_object_048670(in->a[1]);
    return true;
}
