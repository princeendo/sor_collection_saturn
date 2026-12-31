/*
 * @try D0.w=4321
 * @try D0.w=0..67FF/67FF
 * @unreached 001658-00165E no map of the cartridges has the bit for $8000
 * @unreached 001656>001658 the same
 * @mutant (cell + add) => cell
 * @mutant dst + at + i => dst + i
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001592) {
    sor3_enigma(in->a[0], in->a[1], (uint16_t)in->d[0]);
    return true;
}
