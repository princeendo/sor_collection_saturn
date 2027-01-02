/*
 * Callers read: $01A686, nothing.
 * @try A0+70.w=E200 FFE200.w=0..1 A0+68.w=0..6/2
 * @try A0+70.w=E200 FFE200.w=2 A0+68.w=20..28/2 A0+4C.w=9000 A0+48.w=9000 FFE20E.w=0..1 FFE272.l=12345
 * @mutant << 3; => << 2;
 * @mutant up - more : up + more => up + more : up - more
 * @mutant right ? aside : 0u - aside => right ? 0u - aside : aside
 * @mutant 0x68u, 2u => 0x68u, 4u
 */
#include "sor3_b028.h"
#include "sor3_spec.h"

SOR3_SPEC(01BA18) {
    sor3_part_sway_1ba18(in->a[0]);
    return true;
}
