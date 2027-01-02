/*
 * @returns C
 * @try FFACFE.w=0..7 A0+1E.b=0..FF/FF
 * @try FFACFE.w=106..8006/7F00
 * @mutant == 6u => >= 6u
 * @mutant 0x26u, true => 0x20u, true
 * @mutant 0x4Bu, false => 0x4Bu, true
 * @mutant | 0x20u => | 0x30u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016AC0) {
    return sor3_tiles_apart_16ac0(in->a[0]) == sor3_flag(ref, 'C');
}
