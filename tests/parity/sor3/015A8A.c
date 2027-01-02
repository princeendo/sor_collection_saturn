/*
 * Callers read: $013F86, the boss's handler, nothing.
 * @try FFF50C.b=7..8 FFF50B.b=0 A0+1E.b=FF A0+BA.b=55
 * @mutant COLOURS, 2u => COLOURS, 3u
 * @mutant & 0xFDu => & 0xFBu
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(015A8A) {
    sor3_foe_15a8a(in->a[0]);
    return true;
}
