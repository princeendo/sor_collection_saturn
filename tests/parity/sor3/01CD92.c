/*
 * Callers read: $01CCD8, the kind's handler, nothing.
 * @try FFFB04.w=3..5 A0+DF.b=0..7 A0+E.w=FFFE..FFFF
 * @try FFFB04.w=0 A0+DF.b=5..6 A0+E.w=0..1 A0+B2.b=FF A0+58.b=0 A0+1E.b=FF
 * @try FFFB04.w=0 A0+DF.b=0..6 A0+B2.b=0 FFF600.l=? x30
 * @try FFFB04.w=4 A0+DF.b=4..6 A0+1E.b=FF A0+5A.b=FF A0+58.b=FF A0+DE.b=0 A0+FE.w=1234
 * @mutant n > 5u ? 5u => n > 4u ? 4u
 * @mutant != 4u => != 3u
 * @mutant / 655u => / 656u
 * @mutant / 655u < often => / 655u <= often
 * @mutant i < 30u => i < 28u
 * @mutant right ? 2u : 6u => right ? 6u : 2u
 * @mutant 0xB2u, 0x09u => 0xB2u, 0x08u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01CD92) {
    sor3_foe_1cd92(in->a[0]);
    return true;
}
