/*
 * No capture; the only caller ($041CE8) sets the object anew after it and reads no other register.
 *
 * @try from 0409D4 A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0xFFC8u => 0xFFC7u
 * @mutant 0x16u => 0x14u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0432EA) {
    (void)ref;
    sor3_scenery_0432EA(in->a[0]);
    return true;
}
