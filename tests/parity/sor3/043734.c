/*
 * No capture; the only caller ($041CE8) sets the object anew after it and reads no other register.
 *
 * @try from 0409D4 A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0xFF68u => 0xFF69u
 * @mutant 0x1Eu, 2u => 0x1Eu, 1u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(043734) {
    (void)ref;
    sor3_scenery_043734(in->a[0]);
    return true;
}
