/*
 * @try A0+34.b=0..9 D3.w=0
 * @try A0+34.b=C2..C3 D3.w=0
 * @try A0+34.b=0 D3.w=FF..100
 * @try A0+34.b=0 D3.w=8000
 * @mutant strength < 3u => strength <= 3u
 * @mutant strength < 5u => strength <= 5u
 * @mutant strength < 7u => strength <= 7u
 * @mutant before & 0xFF00u => before & 0u
 * @mutant & 0x3Fu => & 0x7Fu
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(02556E) {
    sor3_blow_sound_2556e(in->a[0], (uint16_t)in->d[3]);
    return true;
}
