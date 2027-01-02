/*
 * @mutant 0xFFFAA0 => 0xFFFAA2
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016DA0) {
    sor3_foe_palette_16da0();
    return true;
}
