/*
 * @try D0.w=?
 * @mutant tile << 5 => tile << 4
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(030F58) {
    sor3_vram_tile((uint16_t)in->d[0]);
    return true;
}
