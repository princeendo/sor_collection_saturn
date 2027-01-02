/*
 * Callers read: the carry, and A3 with it. D2 at $0103BE is set by $002F40 before; to D5 $002FD6 only
 * adds a bit.
 * @returns C A3
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 FFEB80.w=0..1 FFEBDB.b=0..10/10 FFEB8C.w=124 FFEBD8.b=0..80/80 FFEBC0.w=100 FFEBC4.w=100 FFEBA8.w=F0 FFEBAA.w=110 A0+28.w=100 A0+2A.w=120 A0+5A.b=FF
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 FFEB80.w=3..5 FFEBDB.b=0 FFEB8C.w=124..128/2 FFEBD8.b=0 FFEBC0.w=100 FFEBC4.w=100 FFEBA8.w=F0 FFEBAA.w=110 A0+28.w=100 A0+2A.w=120 A0+5A.b=0
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 FFEB80.w=1 FFEBDB.b=0 FFEBD8.b=80 FFEBC0.w=FF..101 FFEBC4.w=100 FFEBA8.w=F0 FFEBAA.w=FF..101 A0+28.w=100 A0+2A.w=120 A0+5A.b=FF
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 FFEB80.w=1 FFEBDB.b=0 FFEBD8.b=80 FFEBC0.w=100 FFEBC4.w=100 FFEBA8.w=11F..121 FFEBAA.w=130 A0+28.w=100 A0+2A.w=120
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 FFEB80.w=1 FFEBDB.b=0 FFEBD8.b=80 FFEBC0.w=100 FFEBC4.w=100 FFEBA8.w=8001 FFEBAA.w=7FFF..8000 A0+28.w=0 A0+2A.w=7000
 * @try A0+40.w=8000 A0+44.w=100 FFF710.w=80 FFEB80.w=1 FFEBDB.b=0 FFEBD8.b=80 FFEBC0.w=78..1C9/151 FFEBC4.w=100 FFEBA8.w=F0 FFEBAA.w=110 A0+28.w=100 A0+2A.w=120
 * @try A0+40.w=100 A0+44.w=100 FFF710.w=80 FFEB80.w=1 FFEBDB.b=0 FFEBD8.b=80 FFEBC0.w=100 FFEBC4.w=100..180/20 FFEBA8.w=F0 FFEBAA.w=110 A0+28.w=100 A0+2A.w=120
 * @mutant state != 4u => state != 5u
 * @mutant 0x126u => 0x124u
 * @mutant & 0x9Fu => & 0xFFu
 * @mutant thing + 0x40u) < => thing + 0x40u) <=
 * @mutant thing < 0xFFFFF200u => thing < 0xFFFFEB80u
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(025226) {
    const uint32_t thing = sor3_thing_touched_25226(in->a[0]);
    return (thing != 0u) == sor3_flag(ref, 'C') && (thing == 0u || thing == ref->end.a[3]);
}
