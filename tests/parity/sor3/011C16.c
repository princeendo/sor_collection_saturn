/*
 * Callers read: $011A44, whose end it is: nothing.
 * @try FFFB02.l=3..5 A0+40.w=110 A0+44.w=C8
 * @try FFFB02.l=4 A0+40.w=10F..110 A0+44.w=C7..C8
 * @try FFFB02.l=4 A0+40.w=15F..160 A0+44.w=8000
 * @mutant x >= 0x110u => x > 0x110u
 * @mutant x < 0x160u => x <= 0x160u
 * @mutant >= 0xC8u => > 0xC8u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011C16) {
    sor3_thing_still_11c16(in->a[0]);
    return true;
}
