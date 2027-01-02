/*
 * @mutant sor3_be16(entry + 8) => 0u
 * @mutant list += 10u => list += 8u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(030E5C) {
    return sor3_maps_list(in->a[5]) == ref->end.a[5];
}
