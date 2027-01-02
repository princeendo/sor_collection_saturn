/*
 * No result. Only the left-over list at JP $008ECE has this row, and nothing leads to that
 * list. What its callers ($007DDA, $0486AE: JP $008B08, $049066) do after any state's routine:
 * they read A0 and D7, which this row leaves alone; D0 is written first in JP $00DD46 and
 * JP $002C16, A1 in JP $002C16 and A2 in JP $00DD46.
 * @try from 011218 A0+59.b=0..2 A0+6F.b=0..1 A0+5A.b=0..FF/FF
 * @try from 011218 A0+59.b=80 A0+6F.b=0
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+8C.w=7FFF..8001 A0+4C.l=10000 A0+3C.l=FFF00000
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+8C.w=FFFF A0+4C.l=FFFFBFFF..FFFFC001 A0+3C.l=10000
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+8C.w=1 A0+4C.l=1 A0+3C.l=FFFFFFFE..FFFFFFFF
 * @try from 011218 A0+59.b=0 A0+6F.b=F0..F3 A0+8C.w=123 A0+4C.l=10000 A0+3C.l=0 A0+36.w=10 A0+60.w=E0FF..E101 A0+6C.b=40
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+8C.w=FEDD A0+4C.l=10000 A0+3C.l=0 A0+36.w=10 A0+60.w=E100 A0+6C.b=F..11 A0+58.b=?
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+4C.l=10000 A0+3C.l=0 A0+36.w=40 A0+60.w=DF00 A0+6C.b=F..11 A0+E.w=FFFE..FFFF
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+4C.l=10000 A0+3C.l=0 A0+36.w=110 A0+60.w=E100 A0+6C.b=F..11
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+4C.l=10000 A0+3C.l=0 A0+36.w=80 A0+60.w=E200 A0+6C.b=7F..81
 * @try from 011218 A0+59.b=0 A0+6F.b=0 A0+4C.l=10000 A0+3C.l=0 A0+36.w=8000 A0+60.w=0 A0+6C.b=7F..81
 * @try from 011218 A0+59.b=0 A0+6F.b=4..F/B A0+1E.b=0..1 A0+3C.w=0..FFFF/FFFF A0+4C.l=0..20000/20000
 * @try from 011218 A0+59.b=0 A0+6F.b=4..F/B A0+1E.b=0..1 A0+3C.l=FFFE0000 A0+4C.l=20000
 * @try from 011218 A0+59.b=0 A0+6F.b=4 A0+1E.b=1 A0+8C.w=7FFF..8001 A0+3C.l=FFFF0000 A0+4C.l=FFFF..10000
 * @try from 011218 A0+59.b=0 A0+6F.b=4 A0+1E.b=1 A0+3C.l=80000000 A0+4C.l=FFFFBFFF..FFFFC001
 * @try from 011218 A0+59.b=0 A0+6F.b=4 A0+1E.b=1 A0+3C.l=FFFFFFFF A0+4C.l=80000001..80000002
 * @try from 011218 A0+59.b=0 A0+6F.b=8..FB/F3 A0+1E.b=0..1 A0+E.w=FFFE..FFFF A0+5A.b=FF FFF710.w=100
 * @try from 011218 A0+59.b=0 A0+6F.b=8 A0+1E.b=1 FFF710.w=FFF0
 * @mutant force <= (uint8_t)harm => force < (uint8_t)harm
 * @mutant < 0xFFFFE100u => <= 0xFFFFE100u
 * @mutant harm >>= 2 => harm >>= 1
 * @mutant phase & 0xF3u => phase & 0xFBu
 * @mutant | 0x18u => | 0x16u
 * @mutant + 0x30u => + 0x20u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(JP010E42) {
    sor3_jp_state_10e42(in->a[0]);
    return true;
}
