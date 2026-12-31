/*
 * @returns A1
 * @mutant i < 16u => i < 12u
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(00107A) {
    sor3_fill16(in->a[1], in->d[1]);
    return ref->end.a[1] == in->a[1] + 16u;
}
