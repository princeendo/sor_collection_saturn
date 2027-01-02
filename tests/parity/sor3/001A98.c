/*
 * @mutant & 0xFFFEu => & 0xFFFFu
 * @mutant more & 0xFBu => more
 * @mutant x >= 0x300 => x > 0x300
 * @mutant < -0x80 => <= -0x80
 * @mutant y > 0x200 => y >= 0x200
 * @mutant ^ sor3_r8(object + 0x0Fu) =>
 * @mutant (flags & 8u) == 0u => true
 * @try A0+12.l!=0 A0+0.w=1..2 A0+1E.b=10..11
 * @try A0+12.l!=0 A0+5B.b=4 A0+0F.b=0..1 A0+7C.w=E100 FFE100.w=0..2 FFE102.l=20048100 FFE106.b=1 FFE107.l=F0058201 FFE10B.b=2
 * @try A0+12.l!=0 A0+2.w=240..2C0/40 A0+1E.b=10..18/8 A0+5B.b=0..1
 * @try A0+12.l!=0 A0+2.w=FF00..FF08/8 A0+1E.b=10
 * @try A0+12.l!=0 A0+2.w=100 A0+6.w=FE00..FF00/40 A0+1E.b=10 A0+5B.b=0
 * @try A0+12.l!=0 A0+12.l+=1000 A0+1C.w+=F000 A0+1E.b=10
 * @try A0+12.l!=0 A0+1E.b=0..F
 * @mutant (int16_t)y > 0x200 => (int16_t)y > 0x201
 * @mutant (sor3_r16(object) & 0xFFFEu) => (sor3_r8(object + 1u) & 0xFEu)
 * @mutant (int16_t)y > 0x200 => y > 0x200
 * @mutant (uint32_t)(int16_t)sor3_r16(object + 0x1Cu) => sor3_r16(object + 0x1Cu)
 * @try A0+12.l!=0 A0+6.w=100..200/20 A0+1E.b=10
 * @try A0+12.l!=0 A0+6.w=17F..182 A0+1E.b=10
 * @try A0+12.l!=0 A0+0.w=100 A0+1E.b=10
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001A98) {
    sor3_object_draw(in->a[0]);
    return true;
}
