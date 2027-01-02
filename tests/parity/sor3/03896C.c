/*
 * @try A0+C.w=AC..AF A0+40.w=6DA..6DD FFF710.w=6C0 A0+1E.b=FF
 * @try A0+C.w=AE A0+40.w=100 FFF710.w=11F..121 A0+1E.b=FF
 * @try A0+C.w=AE A0+40.w=170 FFF710.w=F..11 A0+1E.b=FF
 * @try A0+C.w=AC A0+40.w=100 FFF710.w=80 A0+44.w=FFEF..FFF1 A0+1E.b=FF
 * @try A0+C.w=AC A0+40.w=8000 FFF710.w=8000 A0+44.w=7FFF..8000 A0+1E.b=FF
 * @mutant >= 0x6DC => > 0x6DC
 * @mutant < -16 => <= -16
 * @mutant <= -32 => < -32
 * @mutant >= 0x160 => > 0x160
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03896C) {
    sor3_thing_shown(in->a[0]);
    return true;
}
