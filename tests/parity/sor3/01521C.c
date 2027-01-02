/*
 * Callers read: $013F86, the boss's handler, nothing.
 * @try FFACFC.w=0..4/2 A0+D0.w=0..1 A0+1E.b=0 A0+CE.w=FFFF A0+C4.w=FFFF
 * @try FFACFC.w=2 FFACFE.w=5..6 A0+D0.w=0
 * @try FFACFC.w=4 A0+D0.w=8000..8001 FFACFE.w=6
 * @mutant HALVES_SIZE; i => HALVES_SIZE - 4u; i
 * @mutant 0xD0u, 8u => 0xD0u, 7u
 * @mutant 0xC4u, 0x168u => 0xC4u, 0x160u
 * @mutant | 0x30u => | 0x10u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(01521C) {
    sor3_foe_1521c(in->a[0]);
    return true;
}
