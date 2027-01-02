/*
 * Callers read: the carry, and A3 with it. D0 at $025EB8 and $02BE78 is set by $02276A before. Row
 * $02A788, which comes by $023134 at $02A9B6 and saves only D0 and D3, reads D2 at $02A9EE and D1 at
 * $02AA62 if nothing was reached.
 * @returns C A3 D1.w D2.w
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE744.w=100 FFE75B.b=7F..83 FFE758.b=80 FFE728.w=F0 FFE72A.w=110 A0+28.w=100 A0+2A.w=108 FFE70C.w=4E
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE744.w=100 FFE75B.b=80 FFE758.b=7F..81 FFE728.w=F0 FFE72A.w=110 A0+28.w=100 A0+2A.w=108 FFE70C.w=4D..4E
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE744.w=100 FFE75B.b=80 FFE758.b=80 FFE728.w=F0 FFE72A.w=110 A0+28.w=10F..111 A0+2A.w=120 FFE70C.w=4E
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE744.w=100 FFE75B.b=80 FFE758.b=80 FFE728.w=F0 FFE72A.w=110 A0+28.w=E0 A0+2A.w=EF..F1 FFE70C.w=8000
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE744.w=100..180/20 FFE75B.b=80 FFE758.b=80 FFE728.w=F0 FFE72A.w=110 A0+28.w=100 A0+2A.w=108 FFE70C.w=5A
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE744.w=100 FFE75B.b=80 FFE758.b=80 FFE728.w=8001 FFE72A.w=7000 A0+28.w=0 A0+2A.w=0 FFE70C.w=5A
 * @try A0+40.w=100 FFF710.w=80 A0+44.w=100 FFE9C4.w=100 FFE9DB.b=80 FFE9D8.b=80 FFE9A8.w=F0 FFE9AA.w=110 A0+28.w=100 A0+2A.w=108 FFE98C.w=5A FFE75B.b=0 FFE7DB.b=0 FFE85B.b=0 FFE8DB.b=0 FFE95B.b=0
 * @try A0+40.w=100 FFF710.w=100..101
 * @mutant != 0u ? its : => != 0u ? 0u :
 * @mutant 2u * (mine + its) => 2u * mine + its
 * @mutant & 0x81u) != 0x80u => & 0x80u) != 0x80u
 * @mutant >= 0x4Eu => > 0x4Eu
 * @mutant & 0x8000u) == 0u) continue; => & 0x8000u) != 0u && false) continue;
 * @mutant thing + 0x28u)) & 0x8000u) != 0u => thing + 0x28u) - 1u) & 0x8000u) != 0u
 * @mutant thing < 0xFFFFEA00u => thing < 0xFFFFE980u
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(023008) {
    uint16_t left[2] = {(uint16_t)in->d[1], (uint16_t)in->d[2]};
    const uint32_t thing = sor3_thing_reached_23008(in->a[0], left);
    return (thing != 0u) == sor3_flag(ref, 'C') && (thing == 0u || thing == ref->end.a[3]) &&
           left[0] == (uint16_t)ref->end.d[1] && left[1] == (uint16_t)ref->end.d[2];
}
