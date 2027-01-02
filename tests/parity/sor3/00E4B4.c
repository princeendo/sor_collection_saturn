/*
 * @returns C
 * @try FFDF00.w=59..5A FFDF0E.w=2 FFE000.w=5A
 * @try FFDF00.w=5A FFE000.w=59..5A FFE00E.w=2
 * @try FFDF00.w=2 FFDF0E.w=0..3 FFE000.w=8000
 * @try FFDF00.w=2 FFDF0E.w=37..3A FFE000.w=5A
 * @try FFDF00.w=5A FFE000.w=2 FFE00E.w=0..3
 * @try FFDF00.w=8000 FFE000.w=2 FFE00E.w=37..3A
 * @try FFDF00.w=2 FFDF0E.w=8000 FFE000.w=5A
 * @mutant >= 0x5Au => > 0x5Au
 * @mutant frame != 0x38u => frame != 0x36u
 * @mutant & 0xFFFEu => & 0xFFFFu
 */
#include "sor3_b006.h"
#include "sor3_spec.h"

SOR3_SPEC(00E4B4) {
    (void)in;
    return sor3_players_idle() == sor3_flag(ref, 'C');
}
