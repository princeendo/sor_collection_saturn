/*
 * @try FF8850.w=0..4 FF8854.w=0..4/2 FFFF1A.w=7FFF..8000
 * @try FF8854.w=0..4 FFFF1A.w=0..FFFF/FFFF
 * @mutant 0x8000u => 0x4000u
 * @mutant 0xFF8854 => 0xFF8850
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(048442) {
    (void)in, (void)ref;
    sor3_players_chosen_048442();
    return true;
}
