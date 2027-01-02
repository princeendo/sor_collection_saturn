/*
 * @returns C
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=2 D1.w=100 D0.w=51F..521 A0+5C.w=0 A0+58.b=80 A0+C.w=D..F A0+E.w=12..13
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=2 D1.w=100 D0.w=54F..551 A0+5C.w=0 A0+58.b=80 D5.l=?
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=2 D1.w=100 D0.w=540 A0+5C.w=0..1 A0+58.b=0..80/80
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=2 A0.l=FFFFE600..FFFFE700/100 D1.w=100 D0.w=540 A0+5C.w=0 A0+58.b=BA A0+C.w=2 A0+E.w=7
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=2 D1.w=FFF0 D0.w=8000..8001
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=2 D1.w=FBD0..FBE0/4 D0.w=FFF8
 * @try FFFB02.l=5 FF88E0.b=0 FF8894.b=1 A0+0.w=0 D1.w=100 D0.w=540
 * @try FFFB02.l=4..6 FF88E0.b=0..1 FF8894.b=0..2 A0+0.w=2 D1.w=100 D0.w=600
 * @mutant != 5u || => != 5u &&
 * @mutant edge >= x => edge > x
 * @mutant + STRIP) < x => + STRIP) <= x
 * @mutant < 0x0Eu => <= 0x0Eu
 * @mutant < 0xE700u => <= 0xE700u
 * @mutant | 0x45u => | 0x44u
 * @mutant 0x1Au : 0x14u => 0x14u : 0x1Au
 * @mutant STRIP = 0x30 => STRIP = 0x31
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(002F40) {
    uint16_t back = 0u;
    const sor3_edge_t edge = sor3_level_edge(in->a[0], (uint16_t)in->d[0], (uint16_t)in->d[1], &back);
    if ((edge != SOR3_EDGE_FREE) != sor3_flag(ref, 'C')) return false;
    if (edge == SOR3_EDGE_FREE) return ref->end.d[5] == in->d[5];
    /* With the carry the callers read D0 (1: go back), then D2 (where to), and bit 2 of D5. */
    if (ref->end.d[0] != (edge == SOR3_EDGE_BACK ? 1u : 0u) || ref->end.d[5] != (in->d[5] | 4u)) return false;
    return back == (uint16_t)ref->end.d[2];
}
