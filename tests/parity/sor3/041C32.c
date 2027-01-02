/*
 * @returns A1
 * @mutant list + 14u => list + 12u
 * @mutant entry + 10 => entry + 6
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(041C32) {
    return sor3_scenery_041C32(in->a[2], in->a[1]) == ref->end.a[1];
}
