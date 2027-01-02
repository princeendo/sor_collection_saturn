/*
 * No route ran it.
 * Only JP $028A6A calls it, which calls JP $0291C8 next: that sets D0, D1 and A3 before it reads them.
 * @try from 01A7A0 A0+CB.b=7F A0+58.b=F9..FF A0+60.w=EE00 FFEE0E.w=FF3E
 * @try from 01A7A0 A0+CB.b=0 A0+58.b=6 A0+60.w=EE00 FFEE0E.w=3C..4A
 * @try from 01A7A0 A0+CB.b=0 A0+58.b=6 A0+60.w=EE00 FFEE0E.w=13E
 * @try from 01A7A0 A0+CB.b=FF A0+C0.l=3FFF..4001 A0+C4.l=?
 * @try from 01A7A0 A0+CB.b=FF A0+C0.l=FFFFBFFF..FFFFC001 A0+C4.l=?
 * @try from 01A7A0 A0+CB.b=80 A0+C0.l=0 A0+C4.l=3FFF..4001
 * @try from 01A7A0 A0+CB.b=80 A0+C0.l=0 A0+C4.l=FFFFBFFF..FFFFC001
 * @try from 01A7A0 A0+CB.b=80 A0+C0.l=0 A0+C4.l=0 A0+50.l=? A0+54.l=?
 * @try from 01A7A0 A0+CB.b=80 A0+C0.l=8000 A0+C4.l=12345678
 * @mutant n >= 0x0Au => n > 0x0Au
 * @mutant n == 8u ? 4u : n => n
 * @mutant speed < 0 => speed <= 0x4000
 * @mutant & 6u => & 4u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP02929A) {
    sor3_jp_recoil(in->a[0]);
    return true;
}
