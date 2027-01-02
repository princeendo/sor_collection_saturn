/*
 * @returns D7
 * @try D7.w=0..40/8 FFFAA0.w=? FFFAA2.w=EEE
 * @try D7.w=3F..41 FFFAA0.w=FFFF
 * @try D7.w=FFFF FFFAA0.w=FFFF
 * @mutant 0x40u - part => 0x3Fu - part
 * @mutant 6u, part => 7u, part
 * @mutant 0xE0u => 0xF0u
 * @mutant 0x0Eu => 0x0Fu
 * @mutant at < 0xFFFA60 => at < 0xFFFA5E
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(0468B0) {
    sor3_colours_fade_0468B0((uint16_t)in->d[7]);
    return ref->end.d[7] == in->d[7];
}
