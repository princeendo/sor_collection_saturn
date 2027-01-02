/*
 * Callers read: $019406, $01943C and $01945C, nothing.
 * @try FFF676.w=0..1
 * @try FFF676.w=8000..8001
 * @mutant NOISE, 0x12u => NOISE, 0x13u
 * @mutant 0x392u => 0x393u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(019584) {
    sor3_noise_19584();
    return true;
}
