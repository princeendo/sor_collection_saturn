/*
 * @mutant list += 8u => list += 6u
 * @mutant + 1u; => ;
 * @mutant bits << 8 | => bits << 8 | 0x80u |
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(030E42) {
    return sor3_tiles_list(in->a[5]) == ref->end.a[5];
}
