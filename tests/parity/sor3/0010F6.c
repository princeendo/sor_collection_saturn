/*
 * @returns A1 A2
 * @mutant , 32u), 32u) => , 32u), 28u)
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(0010F6) {
    sor3_copy32(in->a[1], in->a[2]);
    return ref->end.a[1] == in->a[1] + 32u && ref->end.a[2] == in->a[2] + 32u;
}
