/*
 * Callers read: $013C02 and $013D2C, nothing.
 * @try FFF70A.b=0..10/10 FFF61E.w=2..6/2
 * @try FFF70A.b=EF FFF61E.w=5
 * @mutant & 0x10u => & 0x20u
 * @mutant != 4u => != 2u
 * @mutant held ? SOR3_ED(k_choice_colours_held) => !held ? SOR3_ED(k_choice_colours_held)
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(013E68) {
    sor3_colours_13e68();
    return true;
}
