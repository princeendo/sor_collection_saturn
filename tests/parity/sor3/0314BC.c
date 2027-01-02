/*
 * @try D7.w=0..1F
 * @try D7.w=20..41
 * @try D7.w=FFFF
 * @mutant amount * 14u => amount * 15u
 * @mutant colour >> 8 => colour >> 8 & 0x0Eu
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(0314BC) {
    sor3_fade_white((uint16_t)in->d[7]);
    return true;
}
