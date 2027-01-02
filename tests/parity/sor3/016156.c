/*
 * Callers read: $013F86, the kinds' handler, nothing.
 * @try A0+44.w=FFBF..FFC1 FFF710.w=100 A0+40.w=140
 * @try A0+44.w=80 FFF710.w=100 A0+40.w=BF..C1
 * @try A0+44.w=80 FFF710.w=100 A0+40.w=27F..281
 * @try A0+44.w=80 FFF710.w=0 A0+40.w=FFBF..FFC1
 * @try A0+44.w=80 FFF710.w=7F00 A0+40.w=7F00
 * @mutant <= -0x40 => < -0x40
 * @mutant 0xFFC0u, 0x180u => 0xFFC0u, 0x17Fu
 * @mutant 0xFFC0u, 0x180u => 0xFFC1u, 0x180u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(016156) {
    sor3_foe_16156(in->a[0]);
    return true;
}
