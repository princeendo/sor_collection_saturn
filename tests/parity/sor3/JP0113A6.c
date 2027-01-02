/*
 * Callers read: JP $010DDA, its one caller, reads +$CB and +$F4 of the object and sets D0 to D3 anew.
 * No route ran it.
 * @try from 00E080 A0+58.b=0..8/4 A0+60.w=E000 A0+C4.l=FFFFE100
 * @try from 00E080 A0+58.b=FF A0+36.w=4003 A0+6C.b=3..4 A0+6F.b=FF A0+C.w=0..6/2
 * @try from 00E080 A0+58.b=B7 A0+36.w=7FC1 A0+6C.b=80..81 A0+60.w=E000 A0+C4.l=FFFFE100
 * @try from 00E080 A0+58.b=77 A0+36.w=3F A0+6C.b=7F..80 A0+89.b=55
 * @try from 00E080 A0+58.b=B7 A0+36.w=0..1 A0+6C.b=40 A0+60.w=E000 A0+C4.l=FFFFE100 A0+40.w=100 FFE040.w=FF..101 A0+44.w=80 FFE044.w=7F..81
 * @try from 00E080 A0.l=FFFFE000 A0+58.b=7 A0+36.w=40 A0+6C.b=40 A0+60.w=DF00 A0+C4.l=FFFFE100 A0+40.w=100 FFDF40.w=FF..101 A0+44.w=80 FFDF44.w=7F..81
 * @try from 00E080 A0+58.b=7 A0+36.w=40 A0+6C.b=40 A0+60.w=E000 A0+C4.l=FFFFE100 A0+40.w=7FFF FFE040.w=8000 A0+44.w=8000 FFE044.w=7FFF
 * @unreached JP0114B0>JP0114BC after MOVEQ #3, which is never 0
 * @mutant energy <= force => energy < force
 * @mutant his < mine => his <= mine
 * @mutant flags & 0xDBu => flags & 0xDFu
 * @mutant 0xD00200u | => 0xD00300u |
 * @mutant his == mine && nearer == 0 => his == mine && nearer >= 0
 * @mutant nearer < 0 ? 2u : 3u => nearer <= 0 ? 2u : 3u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0113A6) {
    sor3_jp_struck_113a6(in->a[0]);
    return true;
}
