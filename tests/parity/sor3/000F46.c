/*
 * @returns N
 * @stuck
 * @try D1.w=0..2/2 x500
 * @try D1.w=0..2/2 x32
 * @try D1.w=0..2/2 A1+2.w=? x32
 * @mutant & 0x0Fu) == 4u => & 0x07u) == 4u
 * @mutant i % 2u == 0u ? => i % 2u != 0u ?
 * @mutant >> 2 & 0x0Fu => >> 1 & 0x0Fu
 * @mutant (held ^ before) & held => held ^ before
 * @mutant (int16_t)place => (int16_t)(place + 2u)
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000F46) {
    return sor3_pad_shake(in->a[1], (uint16_t)in->d[1]) == sor3_flag(ref, 'N');
}
