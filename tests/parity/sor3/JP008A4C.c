/*
 * Callers read: $007DDA (Japan's $0087FC on) goes on with D7.
 * @returns D7
 * @try D7.l=0..70/10 FFFB16.w=0..4/2
 * @try D7.l=0..7000/1000 FFFB16.w=0..3
 * @try D7.l=20000010 FFFB18.w=5..6
 * @try D7.l=20007050 FFFB18.w=B..C FFFB16.w=0
 * @try D7.l=8080 FFFB16.w=2..4/2
 * @try D7.l=2000FFFF FFFB18.w=8000 FFFB16.w=2
 * @try D7.l=FFFFFFFF FFFB18.w=6..C/6
 * @mutant both >= 12u => both > 12u
 * @mutant both >= 6u => both > 6u
 * @mutant choice == 0u => choice == 1u
 * @mutant choice == 2u => choice >= 2u
 * @mutant buttons >> 1 & 0x3030u => buttons >> 1 & 0x1030u
 * @mutant buttons & 0x1010u) << 2 => buttons & 0x1010u) << 1
 * @mutant pads >> 29 => pads >> 28
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(JP008A4C) {
    return sor3_jp_pad_choice_008a4c(in->a[0], in->d[7]) == ref->end.d[7];
}
