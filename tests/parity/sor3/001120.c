/*
 * @returns A1
 * @mutant 80u), 80u) => 80u), 76u)
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001120) {
    sor3_vdp_copy80(in->a[1]);
    return ref->end.a[1] == in->a[1] + 80u;
}
