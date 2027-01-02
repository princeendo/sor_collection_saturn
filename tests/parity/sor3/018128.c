/*
 * @try FFF710.w=1BF..1C1
 * @mutant 0x1C0u => 0x1C1u
 * @mutant (void)sor3_sound_request(1u); =>
 */
#include "sor3_b010.h"
#include "sor3_spec.h"

SOR3_SPEC(018128) {
    (void)ref;
    sor3_foe_18128(in->a[0]);
    return true;
}
