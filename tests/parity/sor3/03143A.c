/*
 * @mutant 0x80u => 0x7Eu
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(03143A) {
    sor3_palette_copy();
    return true;
}
