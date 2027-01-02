/*
 * @returns C
 * @try FFDF00.w=0..1
 * @try FFDF00.w=57..58
 * @try FFDF00.w=8000
 * @mutant >= 0x58u => > 0x58u
 * @mutant state == 0u || =>
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(022A6E) {
    return sor3_player1_gone_22a6e() == sor3_flag(ref, 'C');
}
