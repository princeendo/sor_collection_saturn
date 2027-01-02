/*
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=2 A0+44.w=9F..A1 A0+40.w=137..139
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=2 A0+44.w=9F..A1 A0+40.w=27F..281
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=2 A0+44.w=9F..A1 A0+40.w=337..339
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=2 A0+44.w=9F..A1 A0+40.w=4FF..501
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=2 A0+44.w=8000 A0+40.w=8000..F000/1000
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=2 A0+44.w=FF00 A0+40.w=FF40..FFC0/40
 * @try A0.l=FFFFDF00..FFFFE100/100 A0+58.b=0 A0+3C.w=0 A0+0.w=1D..21 FFFB02.w=2 A0+44.w=A0 A0+40.w=400
 * @try A0+58.b=0..30/10 A0+3C.w=0..100/100 A0+0.w=2 FFFB02.w=2 A0+44.w=A0 A0+40.w=400
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80 A0+5C.w=0 A0+44.w=90 A0+40.w=7F..81
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80 A0+5C.w=0 A0+44.w=90 A0+40.w=8F..90
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80 A0+5C.w=0 A0+44.w=90 A0+40.w=FF..101
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80 A0+5C.w=0 A0+44.w=90 A0+40.w=16F..181
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80 A0+5C.w=0 A0+44.w=A7..A9 A0+40.w=70
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80 A0+5C.w=0 A0+44.w=A7..A9 A0+40.w=190
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=80..81 A0+5C.w=0..1 A0+44.w=A5..A6 A0+40.w=100 A0+F.b=0..1
 * @try A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=100 A0+58.b=0 A0+5C.w=0 A0+44.w=90 A0+40.w=100
 * @try A0+58.b=80 A0+3C.w=0 A0+0.w=2 FFFB02.w=3 FF8850.w=0 A0+44.w=90 A0+40.w=100
 * @mutant <= 0xE000u => < 0xE000u
 * @mutant state == 0x20u => state == 0x22u
 * @mutant sor3_edition != SOR3_JP && =>
 * @mutant x < 0x80u => x <= 0x80u
 * @mutant x >= 0x180u => x > 0x180u
 * @mutant (0x118u - y) >= x => (0x118u - y) > x
 * @mutant + 0xE8u) < x => + 0xE8u) <= x
 * @mutant y >= 0xA6u => y > 0xA6u
 * @mutant & 0xFEu) | 0x44u => & 0xFFu) | 0x44u
 * @mutant sides + i - 2u)) <= => sides + i - 2u)) <
 * @mutant sides + i - 4u)) <= => sides + i - 4u)) <
 * @mutant x < 0x100u => x <= 0x100u
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(002752) {
    sor3_floor_edge(in->a[0]);
    return true;
}
