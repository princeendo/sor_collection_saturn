/*
 * Callers read: $013464, nothing.
 * @try FFF6B0.w=0..1 FFF6A8.w=2
 * @try FFF6B0.w=0 FFF6A8.w=0..D
 * @mutant step >= 2u => step > 2u
 * @mutant step < 8u => step <= 8u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(013BB8) {
    sor3_sound_13bb8();
    return true;
}
