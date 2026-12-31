/*
 * @try A3+C.w=33..35
 * @returns C
 * @mutant 0x34u => 0x35u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0255B2) {
    return sor3_kind_34(in->a[3]) == sor3_flag(ref, 'C');
}
