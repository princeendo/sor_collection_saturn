/*
 * No capture; the only caller ($043B58) reads no register after it.
 *
 * @try from 046488 A2+1E.b=0..FF/FF A2+58.b=0..FF/FF
 * @mutant 0xFFC0u => 0xFFC1u
 * @mutant 0x58u, 0x80u => 0x58u, 0x40u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(043D7A) {
    (void)ref;
    sor3_scenery_043D7A(in->a[2]);
    return true;
}
