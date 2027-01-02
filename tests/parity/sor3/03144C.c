/*
 * @mutant 0x80u => 0x7Cu
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(03144C) {
    sor3_palette_white();
    return true;
}
