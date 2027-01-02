/*
 * No route ran it.
 * Only JP $028352 calls it. At JP $028616 it puts +$DF in D0's low byte alone and takes D0.w as an
 * index: the byte above it is 0 from here (D0 is the place, and its low word is 0).
 * @try from 01A7A0 FFF710.w=0..3
 * @try from 01A7A0 FFF710.w=FE97..FE99
 * @mutant 0x168u => 0x169u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP028450) {
    sor3_jp_enter_right(in->a[0]);
    return true;
}
