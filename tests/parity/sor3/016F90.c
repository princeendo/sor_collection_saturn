/*
 * Callers read: $01438A and $01590A, nothing.
 * @try A0+CE.w=0..6/2 A0+D0.w=0 FFF826.l=FFFFAD00 FFF82A.l=00150000
 * @try A0+CE.w=0 A6.l=12345678
 * @try A0+CE.w=2 A0+D0.w=0..18/4 A0+E.w=0..1
 * @try A0+CE.w=4 A0+D0.w=0..14/4 FFF826.l=00FFAD00 FFF82A.l=00150000
 * @mutant i % 48u == 4u => i % 48u == 0u
 * @mutant piece == 0x18u => piece == 0x14u
 * @mutant i <= CLEARED => i < CLEARED
 * @mutant ? SOR3_ED(k_pieces_right) => ? SOR3_ED(k_pieces_left)
 * @mutant k_second_halves) + place => k_second_halves) + place / 2u
 * @mutant object + 0xCEu, 4u => object + 0xCEu, 2u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(016F90) {
    sor3_shape_step_16f90(in->a[0], in->a[6]);
    return true;
}
