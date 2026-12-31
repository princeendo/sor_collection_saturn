/*
 * @dead FFF800 FFF9FF the code table, which only the unpackers read
 * @mutant list += 8u => list += 6u
 * @mutant + 1u; => ;
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(030E42) {
    return sor3_tiles_list(in->a[5]) == ref->end.a[5];
}
