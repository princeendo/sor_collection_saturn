/*
 * @mutant sor3_w32(PALETTE + i, 0u); =>
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031386) {
    sor3_palette_keep();
    return true;
}
