/*
 * @returns A6
 * @try A6.l=FFFF8000 FF8000.w=3F31
 * @mutant sor3_w8(PALETTE_NEW, 1u) => sor3_w16(PALETTE_NEW, 0x0100u)
 * @mutant colour >> 12 => colour >> 11
 * @mutant (colour & 0x10u) | =>
 * @mutant & 0x100u) >> 3 => & 0x100u) >> 4
 * @mutant & 0x0EEEu =>
 * @mutant 2u * place => place
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(00117A) {
    return sor3_colours_next_00117a(in->a[6]) == ref->end.a[6];
}
