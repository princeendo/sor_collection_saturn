/*
 * Callers read: the loops over the objects ($0115F6, $021FEE, $02204E, $022084, $02210C) take the next
 * object from what they saved.
 * @try A0+0.w=0..4/2 FFFB02.l=4..6 FFF710.w=C0 A0+40.w=7F..81
 * @try A0+0.w=4 FFFB02.l=4 FFF710.w=3F..41 A0+40.w=0
 * @try A0+0.w=4 FFFB02.l=4 FFF710.w=3E..40 A0+40.w=FFFF
 * @try A0+0.w=4 FFFB02.l=4 FFF710.w=0 A0+40.w=FFBF
 * @try A0+0.w=4 FFFB02.l=4 FFF710.w=0 A0+40.w=FFC0..FFC1
 * @try A0+0.w=4 FFFB02.l=10005 FFF710.w=8030 A0+40.w=0
 * @mutant - 0x40u) > => - 0x40u) >=
 * @mutant != 5u => != 4u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011A04) {
    sor3_thing_11a04(in->a[0]);
    return true;
}
