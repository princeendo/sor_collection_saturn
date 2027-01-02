/*
 * @returns D7
 * @try A0+FD.b=0..7 A0+FE.w=0..2 D7.l=FFFFFFFF
 * @try A0+FD.b=2 A0+40.w=1AF..1B1 A0+44.w=CF..D1 D7.l=FFFFFFFF
 * @try A0+FD.b=2 A0+40.w=20F..211 A0+44.w=CF..D1 D7.l=FFFFFFFF
 * @try A0+FD.b=FB A0+40.w=8000 A0+44.w=8000 D7.l=?
 * @try A0+FD.b=2 A0+40.w=8000 A0+44.w=0 D7.l=?
 * @try A0+FD.b=1 FFFF32.b=FF FFFF33.b=FF A0+FE.w=100
 * @mutant 0xFFFF32 : 0xFFFF33 => 0xFFFF33 : 0xFFFF32
 * @mutant 0x210u : 0x1B0u => 0x1B0u : 0x210u
 * @mutant <= (is_first => < (is_first
 * @mutant < 0xD0u => <= 0xD0u
 * @mutant pads &= START => pads &= ~0xFFFFu | START
 * @mutant left == 0u => left != 0u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00E3B0) {
    return sor3_player_walk_off(in->a[0], in->d[7]) == ref->end.d[7];
}
