/*
 * No route ran it.
 * Only JP $0279D8 leads here (by its table); after it it goes on at JP $002C16, which sets what it reads.
 * @try from 01A7A0 A0+3C.l=FFFFFFFE..FFFFFFFF A0+4C.l=0
 * @try from 01A7A0 A0+3C.l=0..1 A0+4C.l=0
 * @try from 01A7A0 A0+3C.l=FFFF0000 A0+4C.l=10000
 * @try from 01A7A0 A0+3C.l=0 A0+4C.l=FFFFBFFF..FFFFC001
 * @try from 01A7A0 A0+3C.l=40000 A0+4C.l=FFFFBFFF..FFFFC001
 * @try from 01A7A0 A0+3C.l=40000 A0+4C.l=7FFFBFFF..7FFFC000
 * @try from 01A7A0 A0+3C.l=0 A0+4C.l=1000 A0+58.b=0..80/80 A0+E.w=FFFE..FFFF
 * @mutant (int32_t)height < 0 => (int32_t)height <= 0
 * @mutant | 0x80u => | 0x40u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP028290) {
    sor3_jp_land_28290(in->a[0]);
    return true;
}
