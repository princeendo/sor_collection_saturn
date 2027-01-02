/*
 * No route ran it.
 * Only JP $028A6A calls it, which goes on at JP $023C4E; that sets D0, D1, D6 and A3 before it reads them.
 * @try from 01A7A0 A0+58.b=FB
 * @try from 01A7A0 A0+58.b=FF A0+6F.b=FE..FF A0+36.w=0..4000/4000 A0+6C.b=40 A0+8A.w=0
 * @try from 01A7A0 A0+58.b=FE A0+6F.b=0 A0+36.w=BFC3..C003/40 A0+6C.b=2..4 A0+8A.w=0..1
 * @try from 01A7A0 A0+58.b=4 A0+6F.b=0 A0+36.w=3F A0+6C.b=80 A0+8A.w=0
 * @try from 01A7A0 A0+58.b=5 A0+6F.b=0 A0+36.w=1 A0+6C.b=7F A0+8A.w=8000
 * @try from 01A7A0 A0+58.b=24 A0+6F.b=0 A0+36.w=0 A0+6C.b=0..1 A0+8A.w=100
 * @mutant left <= 0 && lives => left < 0 && lives
 * @mutant 0xDBu => 0xFBu
 * @mutant lives == 0u => lives <= 1u
 * @mutant + 0x34) => + 0x35)
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0291C8) {
    return sor3_jp_part_hit(in->a[0]) == sor3_spec_dropped();
}
