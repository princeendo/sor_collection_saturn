/*
 * The upper halves of D4 and D5 are what the object before left there; here they are parameters.
 * @try A0+95.b=0..3 D4.l=12340000 D5.l=56780000
 * @try A0+95.b=0..3 D4.l=? D5.l=? x4
 * @try A0+95.b=0..1 A0+40.l=390000..470000/20000 A0+44.l=D00000 D4.l=FFFF0000 D5.l=80000000
 * @try A0+95.b=3 A0+40.l=900000..B00000/10000 A0+44.l=880000 D4.l=0 D5.l=0 A0+E.w=30..31 A0+6F.b=7F
 * @try A0+95.b=3 A0+40.l=A00000 A0+44.l=780000..980000/10000 D4.l=0 D5.l=0
 * @mutant next >= 4u => next > 4u
 * @mutant rest[0], => 0u,
 * @mutant rest[1], => 0u,
 * @mutant 0xFFFAC400u => 0xFFFBC400u
 * @mutant frame(object, 0x14u) => frame(object, 0x12u)
 * @mutant return 1u; => return 0u;
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(020FAA) {
    const uint16_t rest[2] = {(uint16_t)(in->d[4] >> 16), (uint16_t)(in->d[5] >> 16)};
    return sor3_foe_rounds_20faa(in->a[0], rest) == sor3_spec_dropped();
}
