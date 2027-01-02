/*
 * @try A1+1E.b=0..FF/FF
 * @mutant 0x1Eu, 2u => 0x1Eu, 1u
 * @mutant 0x74u => 0x75u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04623A) {
    (void)ref;
    sor3_screen_object_04623A(in->a[1]);
    return true;
}
