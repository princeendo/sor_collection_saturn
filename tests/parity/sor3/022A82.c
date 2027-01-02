/*
 * @returns C
 * @try FFE000.w=0..1
 * @try FFE000.w=57..59
 * @try FFE000.w=8000
 * @mutant >= 0x58u => > 0x58u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(022A82) {
    return sor3_player2_gone_22a82() == sor3_flag(ref, 'C');
}
