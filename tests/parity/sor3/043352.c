/*
 * No capture; the only caller ($041CE8) sets the object anew after it and reads no other register.
 *
 * @try from 041334 A1+1E.b=0..FF/FF A1+5A.b=0..FF/FF
 * @mutant 0x16Cu => 0x16Du
 * @mutant 0x1Eu, 4u => 0x1Eu, 8u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(043352) {
    (void)ref;
    sor3_scenery_043352(in->a[1]);
    return true;
}
