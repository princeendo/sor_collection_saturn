/*
 * @returns D0.w
 * @try FFFF00.l=? x4
 * @try FFFF00.l=0
 * @mutant 41u => 43u
 * @mutant 0x2A6D365Au => 0x2A6D365Bu
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(00114A) {
    return sor3_random() == ref->end.d[0];
}
