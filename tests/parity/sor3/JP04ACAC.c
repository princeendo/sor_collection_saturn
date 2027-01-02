/*
 * @returns D0.w
 * @try D0.w=FFFD..FFFF D5.l=?
 * @mutant row < 2u => row < 3u
 * @mutant 0x80u << 16 => 0x40u << 16
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(JP04ACAC) {
    return sor3_text_letter_jp04ACAC(in->d[5], (uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}
