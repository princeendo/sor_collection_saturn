/*
 * @try FF8804.b=0..1 FF8805.b=0..2
 * @try FF8804.b=1E..20
 * @mutant 0x20u)) return => 0x1Fu)) return
 * @mutant 12u), 6u => 12u), 5u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03676C) {
    sor3_colours_3676c();
    return true;
}
