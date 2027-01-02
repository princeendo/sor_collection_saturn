/*
 * @try A0+D0.w=0..2 A0+E.w=FFFE..FFFF
 * @try A0+D0.w=8000..8001
 * @try A0+D0.w=0 A0+40.l=1000000 FFF710.l=5FFFFF..600001
 * @try A0+D0.w=0 A0+40.l=0 FFF710.l=10000
 * @try A0+D0.w=0 A0+40.l=90000000 FFF710.l=0
 * @try A0+D0.w=0 A0+58.b=FF A0+1E.b=FF
 * @try A0+D0.w=0 A0+58.b=0 A0+1E.b=0
 * @mutant < 0xA0 << 16 => <= 0xA0 << 16
 * @mutant 0xF7u => 0xFFu
 * @mutant (left & 0x8000u) == 0u => left != 0u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(030666) {
    sor3_wait_then_turn(in->a[0]);
    return true;
}
