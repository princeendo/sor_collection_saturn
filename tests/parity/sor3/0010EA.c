/*
 * @returns A1 A2
 * @mutant i < 24u => i < 20u
 * @mutant src + 24u => src + 28u
 * @mutant dst + 24u => dst + 28u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(0010EA) {
    sor3_copy56_0010ea(in->a[1], in->a[2]);
    return ref->end.a[1] == in->a[1] + 56u && ref->end.a[2] == in->a[2] + 56u;
}
