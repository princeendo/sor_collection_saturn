/*
 * @try FF8806.b=0..8 FF8807.b=0..1
 * @try FF8806.b=0 FF8807.b=FE..FF
 * @mutant ? 0x0ACCu : 0x0244u => ? 0x0244u : 0x0ACCu
 * @mutant step ^ 1u => step ^ 3u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(0394CE) {
    sor3_colours_394ce();
    return true;
}
