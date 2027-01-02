/*
 * @try D0.w=FF80 D1.w=0..9
 * @try D1.w=7FFF
 * @mutant 0x8310u => 0x8314u
 * @mutant 4u * digit => 2u * digit
 * @mutant cell + 2u => cell + 1u
 * @mutant cell + 1u => cell + 2u
 * @mutant cell + 3u => cell + 2u
 * @mutant vram + 0x80u => vram + 0x82u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(007382) {
    sor3_big_digit_007382((uint16_t)in->d[0], (uint16_t)in->d[1]);
    return true;
}
