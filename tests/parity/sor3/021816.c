/*
 * @try A0+68.w=0..1 A0+1E.b=0..1
 * @try A0+68.w=8000..8001 A0+1E.b=EE..EF A0+48.l=FFFE8000 A0+4C.l=12345
 * @mutant object + 0x48u => object + 0x4Cu
 * @mutant if (!over(object)) return; => (void)over(object);
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021816) {
    sor3_gone_on_21796(in->a[0]);
    return true;
}
