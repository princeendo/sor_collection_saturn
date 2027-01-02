/*
 * @try FFEB8C.w=3F..41 A0+1E.b=0..2/2
 * @try FFEC8C.w=40 A0+1E.b=FD..FF
 * @mutant { (void)object; } => { sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 2u); }
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016A9A) {
    sor3_foe_16a9a(in->a[0]);
    return true;
}
