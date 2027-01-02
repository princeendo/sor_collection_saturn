/*
 * @returns D0.w Z
 * @try FFE100.w=0..1 FFE200.w=0..1 FFE600.w=0..1 FFE700.w=1
 * @try FFE100.w=0 FFE200.w=0 FFE300.w=0 FFE400.w=0 FFE500.w=0 FFE600.w=0..1
 * @try FFE100.w=1 FFE200.w=8000 FFE300.w=100 FFE400.w=1 FFE500.w=1 FFE600.w=1
 * @mutant 6u => 7u
 * @mutant 0xFFE100u => 0xFFE000u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022438) {
    const uint16_t n = sor3_foes_used_22438();
    return n == (uint16_t)ref->end.d[0] && (n == 0u) == sor3_flag(ref, 'Z');
}
