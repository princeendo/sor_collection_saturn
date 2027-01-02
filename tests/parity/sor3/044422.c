/*
 * @returns D2
 * No capture. The only caller ($0442C6) tests D2 after all three calls.
 *
 * @try from 048442 FFFB04.w=0..7 FFFB02.w=0..3
 * @try from 048442 FFFB04.w=0..7 FFFB02.w=4..7
 * @mutant + 6u => + 4u
 * @mutant << 6 => << 5
 * @mutant << 3 => << 2
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(044422) {
    (void)in;
    return ref->end.d[2] == (sor3_level_listed_044422() ? 1u : 0u);
}
