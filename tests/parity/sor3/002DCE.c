/*
 * @returns A0 A3
 * @try D7.l=0..3 FFE000.w=59..5B FFE0FC.b=80..81
 * @try D7.l=1 FFE000.w=8000
 * @mutant < 0x5Au => <= 0x5Au
 * @mutant & 1u) != 0u; => & 2u) != 0u;
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(002DCE) {
    const uint32_t leads = sor3_first_player(in->d[7]);
    return leads == ref->end.a[0] && (leads ^ 0xFFFFDF00u ^ 0xFFFFE000u) == ref->end.a[3];
}
