/*
 * Callers read: JP $0113A6, which tests the carry and zero. No route ran it.
 * @returns C Z
 * @try from 011218 A0.l=FFFFDF00 A1.l=FFFFE000 FFDF44.w=100..102 FFE044.w=101
 * @try from 011218 A0.l=FFFFE000 A1.l=FFFFDF00 FFDF44.w=7FFF..8001 FFE044.w=8000
 * @try from 011218 A0.l=FFFFE000 A1.l=FFFFDF00 FFDF44.w=0..FFFF/FFFF FFE044.w=1
 * @mutant (int32_t)sor3_r16(other => (int16_t)sor3_r16(other
 * @mutant other + 0x44u => object + 0x44u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(JP01150A) {
    const int32_t depth = sor3_jp_depth_1150a(in->a[0], in->a[1]);
    return (depth < 0) == sor3_flag(ref, 'C') && (depth == 0) == sor3_flag(ref, 'Z');
}
