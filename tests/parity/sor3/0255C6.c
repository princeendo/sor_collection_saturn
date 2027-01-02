/*
 * @returns C
 * @try A0+C.w=1A..1E/2 A3+C.w=0
 * @try A0+C.w=CC..D2/2 A3+C.w=0
 * @try A0+C.w=D8..E0/2 A3+C.w=0
 * @try A0+C.w=F4..F8/2 A3+C.w=0
 * @try A0+C.w=0 A3+C.w=32..36/2
 * @mutant case 0x1Cu: =>
 * @mutant case 0xCEu: =>
 * @mutant case 0xD0u: =>
 * @mutant case 0xDAu: =>
 * @mutant case 0xDEu: =>
 * @mutant case 0xF6u: return => case 0xF8u: return
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(0255C6) {
    return sor3_blow_quiet_255c6(in->a[0], in->a[3]) == sor3_flag(ref, 'C');
}
