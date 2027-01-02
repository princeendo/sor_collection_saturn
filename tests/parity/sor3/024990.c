/*
 * Its caller $02851E reads +$58 and not the carry; D2 at $010B7A and D3 at $028D04 are set before.
 * @returns C
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A3+5C.w=0..1 A3+58.b=80..81 A3+3C.w=0..1 A3+40.w=100 A3+44.w=100 A3+28.w=100 A3+2A.w=120 A0+F.b=0..1
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A3+5C.w=0 A3+58.b=0..F0/10 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=100 A3+2A.w=120
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=FF..101 A3+2A.w=120
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=E0 A3+2A.w=FF..101
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100 A3+28.w=8000..8101/101 A3+2A.w=7FFF..8000
 * @try A0+40.w=100..101 A0+44.w=100 FFF710.w=100 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=F8..249/151 A3+44.w=100 A3+28.w=0 A3+2A.w=7000
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 A3+5C.w=0 A3+58.b=80 A3+3C.w=0 A3+40.w=100 A3+44.w=100..180/20 A3+28.w=100 A3+2A.w=120
 * @mutant (int16_t)x > (int16_t)sor3_r16(other + 0x2Au) => x > sor3_r16(other + 0x2Au)
 * @mutant other + 0x28u)) & 0x8000u => other + 0x28u) - 1u) & 0x8000u
 * @mutant || sor3_off_screen(other) =>
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(024990) {
    return sor3_hold_it_24990(in->a[0], in->a[3]) == sor3_flag(ref, 'C');
}
