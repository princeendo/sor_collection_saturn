/*
 * @returns Z
 * @try FFF602.w=2..3 FFF600.w=0..4/2
 * @try FFF602.w=1 FFF600.w=FFFC
 * @mutant & 3u => & 1u
 * @mutant i < 22u => i < 20u
 */
#include "sor3_b003.h"
#include "sor3_spec.h"

SOR3_SPEC(0021E6) {
    return sor3_logo_shine() == sor3_flag(ref, 'Z');
}
