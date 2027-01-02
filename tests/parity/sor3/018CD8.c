/*
 * Callers read: $0187DE goes on to $0187E8, where $0219F4 may find nobody and then leaves D1.w and D2.w as
 * they are here: $018800 and $0210F2 read them. $018A7E reads the carry. The upper halves of D0 and D1:
 * $011330 masks with $FFFE as a long, $024A70 with 1.
 * @returns D1.w D2.w C
 * @try A0+8A.w=0 A0+6C.b=5E..80 A0+B0.l=00640060 A0+B4.l=00500040 A0+B8.l=00300020 A0+BC.b=0..1
 * @try A0+8A.w=0..1 A0+6C.b=1F..21 A0+B0.l=00640060 A0+B4.l=00500040 A0+B8.l=00300020 A0+BC.b=5..6
 * @try A0+8A.w=0 A0+6C.b=2F..31 A0+B0.l=00640060 A0+B4.l=00500040 A0+B8.l=00300020 A0+BC.b=3..5 A0+CC.b=FF A0+AE.w=FFF0
 * @try A0+8A.w=4EC A0+6C.b=F..10 A0+B0.l=FFFFFFFF A0+B4.l=00000000 A0+BC.b=2
 * @mutant energy < sor3_r16 => energy <= sor3_r16
 * @mutant 0x34u * sor3_r16 => 0x33u * sor3_r16
 * @mutant (rest & 0x80u) != 0u ? 0u : rest => rest
 * @mutant (uint16_t)(5u - n) => (uint16_t)(6u - n)
 * @mutant seen->x = (uint16_t)(n << 5); =>
 * @mutant if (n == 6u || n => if (n
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(018CD8) {
    sor3_seen_t seen = {0u, 0u, (uint16_t)in->d[1], (uint16_t)in->d[2], 0u};
    return sor3_foe_colours_18cd8(in->a[0], &seen) == sor3_flag(ref, 'C') && seen.way == (uint16_t)ref->end.d[1]
        && seen.x == (uint16_t)ref->end.d[2];
}
