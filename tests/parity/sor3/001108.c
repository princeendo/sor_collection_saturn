/*
 * @returns A1
 * @mutant 128u), 128u => 128u), 124u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(001108) {
    sor3_vdp_copy128_001108(in->a[1]);
    return ref->end.a[1] == in->a[1] + 128u;
}
