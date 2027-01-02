/*
 * @try A0.l=FFFFE100 FFF801.b=1..3 FFE1CC.b=2
 * @try A0.l=FFFFE100 FFF801.b=80..82 FFE140.l=? FFE144.l=? FFE340.l=? FFE344.l=?
 * @try A0.l=FFFFE200..FFFFE300/100 FFF801.b=0..3 FFE2CC.b=1..3
 * @try A0.l=FFFFE200 FFF801.b=FF FFE2CC.b=2
 * @mutant < 2u || => < 3u ||
 * @mutant != 0xE100u => == 0xE200u
 * @mutant == 2u) => >= 2u)
 * @mutant third + 0x44u, y => third + 0x44u, x
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(015DF4) {
    sor3_foe_swap_15df4(in->a[0]);
    return true;
}
