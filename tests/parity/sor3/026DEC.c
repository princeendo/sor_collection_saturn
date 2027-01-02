/*
 * @returns C
 * @try FFDF00.w=0..1 FFDF5C.w=0 FFE000.w=0
 * @try FFDF00.w=5..6 FFDF5C.w=0 FFE000.w=0
 * @try FFDF00.w=A..B FFDF5C.w=0 FFE000.w=0
 * @try FFDF00.w=57..58 FFDF5C.w=0 FFE000.w=0
 * @try FFDF00.w=8000 FFDF5C.w=0 FFE000.w=0
 * @try FFDF00.w=2 FFDF5C.w=0..1 FFE000.w=0
 * @try FFDF00.w=0 FFE000.w=2 FFE05C.w=0..1
 * @mutant state >= 6u => state > 6u
 * @mutant <= 0x0A => < 0x0A
 * @mutant >= 0x58 => > 0x58
 * @mutant || sor3_r16(0xFFDF5C) != 0u =>
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(026DEC) {
    return sor3_first_away_26dec() == sor3_flag(ref, 'C');
}
