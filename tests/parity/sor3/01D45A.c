/*
 * Callers read: $01CCD8, the kind's handler, nothing.
 * @try A0+D0.w=0..1 A0+E.w=FFFE..FFFF
 * @try A0+D0.w=8000..8001
 * @mutant 0xFE0220u => 0xFE0221u
 * @mutant 0xC0u, 0x46u => 0xC0u, 0x47u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01D45A) {
    sor3_foe_1d45a(in->a[0]);
    return true;
}
