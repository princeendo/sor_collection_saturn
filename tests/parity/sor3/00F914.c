/*
 * @try from 00F9CA A0+C.w=0..D A0+E4.b=0
 * @mutant 0x0Cu) >> 1 => 0x0Cu) >> 2
 * @mutant return 1u => return 0u
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00F914) {
    return sor3_player_f914(in->a[0]) == sor3_spec_dropped();
}
