/*
 * @try A0+1E.b=10 A0+3C.w=FFFF A0+5A.b=0 A0+2.w=FFEF..FFF1 A0+44.w=80 FFF606.w=3
 * @try A0+1E.b=10 A0+3C.w=FFFF A0+5A.b=0 A0+2.w=14F..151 A0+44.w=80 FFF606.w=3
 * @try A0+1E.b=10 A0+3C.w=FFFF A0+5A.b=0 A0+2.w=80 A0+44.w=FFE5..FFE7 FFF606.w=3
 * @try A0+1E.b=10 A0+3C.w=FFFF A0+5A.b=0 A0+2.w=80 A0+44.w=F5..F7 FFF606.w=3
 * @try A0+1E.b=10 A0+3C.w=FFFF A0+5A.b=0 A0+2.w=80 A0+44.w=80 FFF606.w=4D..50 A0+A.b=0..80/80
 * @try A0+1E.b=14 A0+3C.w=FFFF A0+5A.b=0..10/10 A0+2.w=1080 A0+44.w=1080 FFF710.w=1000 FFF718.w=1000 FFF606.w=3
 * @try A0+1E.b=10 A0+3C.w=0 A0+5A.b=0 A0+2.w=80 A0+44.w=80 FFF606.w=3 A0+C.w=17..19
 * @try A0+1E.b=10 A0+3C.w=7FFF..8000 A0+5A.b=0 A0+2.w=80 A0+44.w=80 FFF606.w=3 A0+C.w=43..47
 * @try A0+1E.b=4
 * @mutant < 0x60u || x >= => <= 0x60u || x >=
 * @mutant x >= 0x1C0u => x > 0x1C0u
 * @mutant y < 0x60u => y <= 0x60u
 * @mutant y >= 0x170u => y > 0x170u
 * @mutant >= 0x4Fu => >= 0x50u
 * @mutant != 0x46u => != 0x48u
 * @mutant (size + count + 1u) => (size + count)
 * @mutant + 0x7Au => + 0x74u
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(00200A) {
    sor3_shadow(in->a[0]);
    return true;
}
