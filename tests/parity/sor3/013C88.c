/*
 * Callers read: $013C76, which calls it three times over one list, A6 and D1.
 * @returns A6
 * @try D1.w=0..2000/2000
 * @mutant 0u, 8u, add => 0u, 7u, add
 * @mutant 0u, 8u, add => 1u, 8u, add
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(013C88) {
    return ref->end.a[6] == sor3_cells_13c88(in->a[6], (uint16_t)in->d[1]);
}
