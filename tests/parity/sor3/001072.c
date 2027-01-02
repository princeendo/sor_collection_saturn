/*
 * @returns A1
 * @mutant to + 16u => to + 12u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(001072) {
    sor3_fill32_001072(in->a[1], in->d[1]);
    return ref->end.a[1] == in->a[1] + 32u;
}
