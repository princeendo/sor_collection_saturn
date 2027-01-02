/*
 * @returns D7
 * @try D7.w=2000..2007 FFFB18.w=0..12/2
 * @try D7.w=2100..2700/100 FFFB18.w=0..12/2
 * @try D7.l=FFFFFFFF FFFB18.w=0..12/2
 * @try D7.l=? FFFB18.w=? x8
 * @try D7.w=DFFF FFFB18.w=2..4/2
 * @try D7.w=2001 FFFB18.w=8002..8004
 * @mutant choice >= 12u => choice > 12u
 * @mutant choice >= 6u => choice > 6u
 * @mutant choice != 2u => choice == 4u
 * @mutant (buttons & 0x0101u) << 2 => (buttons & 0x0101u) << 1
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(JP008AB0) {
    return sor3_jp_pad_turn(in->d[7]) == ref->end.d[7];
}
