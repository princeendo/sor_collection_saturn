/*
 * D7 is what Japan's callers set: $0A or $14; the USA's row sets it itself.
 * @try A0+A0.w=0..1 D7.w=14 A0+50.l=0..10000/10000
 * @try A0+A0.w=8000 D7.w=14 A0+50.l=1
 * @try A0+A0.w=0 D7.w=A A0+50.l=FFFF0000
 * @mutant frames = 10u => frames = 20u
 * @mutant left != 0u ? => left > 1u ?
 * @mutant 0x3F035Cu => 0x3F035Du
 * @mutant == 0u) { => == 1u) {
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(026D1C) {
    sor3_steps_sound_26d1c(in->a[0], (uint16_t)in->d[7]);
    return true;
}
