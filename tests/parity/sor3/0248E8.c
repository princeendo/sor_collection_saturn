/*
 * Callers read: A3, also if nobody is held: $0248D8 sets bit 5 of +$58 of the slot after the last. D0 and
 * D1 at $01989E and $01B240 are set by $02276A before.
 * @returns A3
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=F0 A0+2A.w=110 A3+5C.w=0..1 A3+58.b=80..81 A3+3C.w=0..1 A3+40.w=100 A3+44.w=100 A3+28.w=100 A3+2A.w=120 D6.w=0 A0+F.b=0..1
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=F0 A0+2A.w=110 A3+5C.w=0 A3+58.b=0..F0/10 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=100 A3+2A.w=120 D6.w=0
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=100 A0+2A.w=110 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=D0 A3+2A.w=FF..101 D6.w=0
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=100 A0+2A.w=110 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=10F..111 A3+2A.w=120 D6.w=0
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=0 A0+2A.w=7000 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=8001 A3+2A.w=7FFF..8000 D6.w=0
 * @try A0+40.w=100..101 A0+44.w=100 FFF710.w=100 A0+28.w=0 A0+2A.w=7000 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=F8..249/151 A3+44.w=100 A3+28.w=100 A3+2A.w=120 D6.w=0
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=F0 A0+2A.w=110 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100..180/20 A3+28.w=100 A3+2A.w=120 D6.w=0
 * @try A3+58.b=0 D6.w=0..2 A3+158.b=0
 * @try A3+58.b=0 A3+15C.w=0 D6.w=1 A3+158.b=80 A3+13C.w=0 A3+140.w=100 A3+144.w=100 A3+128.w=100 A3+12A.w=120 A0+40.w=100 A0+44.w=100 FFF710.w=80 A0+28.w=F0 A0+2A.w=110
 * @mutant i <= more => i < more
 * @mutant from += 0x100u => from += 0x80u
 * @mutant (uint16_t)from == (uint16_t)object || =>
 * @mutant        break; =>        from += 0x100u; break;
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(0248E8) {
    return sor3_hold_one_248e8(in->a[0], in->a[3], (uint16_t)in->d[6]) == ref->end.a[3];
}
