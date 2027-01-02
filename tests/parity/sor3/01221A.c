/*
 * Callers read: $011F58, $012058, $012136 and $012154 go on to $001C44 with A0.
 * @try A0+58.b=0 A0+5B.b=0..FF/FF A0+3C.l=? A0+E.w=? A0+30.w=? A0+6A.w=?
 * @mutant 0x30u, 8u => 0x30u, 4u
 * @mutant | 0x40u => | 0x20u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(01221A) {
    sor3_piece_part_1221a(in->a[0]);
    return true;
}
