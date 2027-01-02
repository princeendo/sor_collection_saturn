/*
 * No capture; the only caller ($043C94) reads no register after it.
 *
 * @try from 0404B4 A2+1E.b=0..FF/FF A2+5A.b=0..FF/FF
 * @mutant 6u << 16 => 4u << 16
 * @mutant 0x1Eu, 4u => 0x1Eu, 8u
 * @mutant 3u << 12 => 2u << 12
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(04348C) {
    (void)ref;
    sor3_scenery_04348C(in->a[2]);
    return true;
}
