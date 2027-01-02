/*
 * No route ran it.
 * Only JP $028352 calls it, with D1 0, 4, 8 and 12; neither it nor what follows reads A4.
 * @try from 01A7A0 D1.w=0..C/4
 * @mutant object + 0x48u => object + 0x4Cu
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP028642) {
    sor3_jp_enter_speed(in->a[0], (uint16_t)in->d[1]);
    return true;
}
