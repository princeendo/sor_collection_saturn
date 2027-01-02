/*
 * @returns C A2
 * @try FFE700.w=1 FFE780.w=1 FFE800.w=1 FFE880.w=1 FFE900.w=1 FFE980.w=0..1
 * @try FFE700.w=1 FFE780.w=1 FFE800.w=1 FFE880.w=1 FFE900.w=1 FFE980.w=8000
 * @try FFE700.w=1 FFE780.w=0
 * @try FFE700.w=0
 * @mutant < 0xFFFFEA00u => < 0xFFFFE980u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00CAB0) {
    (void)in;
    const uint32_t slot = sor3_slot_cab0();
    return (slot != 0u) == sor3_flag(ref, 'C') && (slot != 0u ? slot : 0xFFFFEA00u) == ref->end.a[2];
}
