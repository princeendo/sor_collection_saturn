/*
 * Callers read: $011A44, whose end it is: nothing. No route ran it.
 * @try from 011C16 A0+6A.w=0..2 FFF608.b=0..1 A0+1E.b=FF
 * @try from 011A04 A0+6A.w=0..2 FFF608.b=0..1 A0+1E.b=FF
 * @try from 011A04 A0+6A.w=8000..8001 FFF608.b=FE
 * @mutant & 0xEFu => & 0xDFu
 * @mutant (sor3_r8(0xFFF608) & 1u) == 0u => (sor3_r8(0xFFF608) & 1u) != 0u
 * @mutant & 0x8000u) != 0u => & 0xFFFFu) == 0u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011C44) {
    sor3_thing_blink_11c44(in->a[0]);
    return true;
}
