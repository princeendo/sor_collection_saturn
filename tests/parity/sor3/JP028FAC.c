/*
 * No route ran it. Its caller, Japan's part of row $027750, reads nothing of it.
 * @try from 027A0A A0+70.w=DF00 FFDF40.l=1234567 FFDF44.l=89ABCDE FFDF0E.w=0..1
 * @try from 027A0A A0+70.w=DF00 A0+E.w=0..1 A0+58.b=FF
 * @mutant other + 0x44u => other + 0x40u
 * @mutant object + 0x44u => object + 0x40u
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(JP028FAC) {
    sor3_jp_part_drop_28fac(in->a[0]);
    return true;
}
