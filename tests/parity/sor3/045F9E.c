/*
 * No capture in the USA and Europe; Japan's calls show that nothing is read after it.
 *
 * @try from 048442 FF8804.b=0 FF8805.b=0..11
 * @try from 048442 FF8804.b=1..4 FF8805.b=E..F
 * @try from 048442 FF8804.b=0 FF8805.b=FE..FF
 * @mutant == 15u => == 14u
 * @mutant COUNT_A, 4u => COUNT_A, 5u
 * @mutant 0xFFFA60u => 0xFFFA62u
 * @mutant i < 12u => i < 10u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(045F9E) {
    (void)in, (void)ref;
    sor3_screen_glint_045F9E();
    return true;
}
