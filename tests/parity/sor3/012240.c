/*
 * @try A0+C.w=6A..81
 * @try FFFB02.l=1..6 A0+5B.b=FF
 * @try FFFB02.l=10002..10005/3
 * @mutant 0x146u => 0x147u
 * @mutant where == 5u => where == 4u
 * @mutant / 2u, 1u => / 2u + 1u, 1u
 * @mutant & 0x7Eu => & 0x7Fu
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(012240) {
    sor3_piece_start_12240(in->a[0]);
    return true;
}
