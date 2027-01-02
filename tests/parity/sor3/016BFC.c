/*
 * @returns C
 * @try FFACFE.w=0..6
 * @mutant 0x24u, halves, odd, 0 => 0x24u, halves, 0, odd
 * @mutant 0x4Bu, halves => 0x3Fu, halves
 * @mutant halves = step + 1 => halves = step
 * @mutant step == 6u => step == 5u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016BFC) {
    return sor3_tiles_together_16bfc() == sor3_flag(ref, 'C');
}
