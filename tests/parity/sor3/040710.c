/*
 * No capture; the only caller ($03F048) reads no register after it.
 *
 * @try from 0404B4 A2+1E.b=0..FF/FF A2+5A.b=0..FF/FF
 * @mutant 0x1Eu, 4u => 0x1Eu, 8u
 * @mutant 0xE2u => 0xE3u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(040710) {
    (void)ref;
    sor3_scenery_040710(in->a[2]);
    return true;
}
