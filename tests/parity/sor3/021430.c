/*
 * No route ran it in the USA and Europe.
 * Callers read: +$58 only. D0 at $01C51C is set by $02276A before. D2, which $0118F6 leaves, is read at
 * $01CADE in row $01C338 if $0219F4 found nobody at $01CAB6.
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=57..58 A3+5C.w=0 A3+58.b=80..81 A3+3C.w=0 A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=100 D4.w=10 A0+F.b=0..1
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0..1 A3+58.b=0..80/10 A3+3C.w=0 A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=100 D4.w=10
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0 A3+58.b=80 A3+3C.w=0..FFFF/FFFF A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=100 D4.w=10 A0+58.b=0
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=10F..111 D4.w=10 A0+F.b=FE..FF
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=EF..F1 D4.w=10
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=8100 D4.w=10
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+44.w=100 A0+44.w=100 A0+40.w=100 FFF710.w=80 A3+40.w=100 D4.w=FFFF
 * @try from 021278 A3.l=FFFFDF00 A3+0.w=2 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+44.w=100..180/20 A0+44.w=100 A0+40.w=100..241/141 FFF710.w=100 A3+40.w=100 D4.w=200
 * @mutant state >= 0x58u => state > 0x58u
 * @mutant & 0xB0u => & 0x90u
 * @mutant > (int16_t)apart => >= (int16_t)apart
 * @mutant (int16_t)distance => (uint16_t)distance
 * @mutant right ^ 1u => right
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021430) {
    sor3_hold_take_21430(in->a[0], in->a[3], (uint16_t)in->d[4]);
    return true;
}
