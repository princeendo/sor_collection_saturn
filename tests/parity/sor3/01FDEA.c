/*
 * @try A0+C.w=43..45 A0+9D.b=0..1 FFE200.w=0..1 FFE20E.w=FFFE..FFFF
 * @try A0+C.w=44 A0+9D.b=FE..FF FFE600.w=0..1 FFE61E.b=0 FFE6CE.l=FFFFFFFF
 * @try A0+C.w=44 A0+9D.b=0 FFE300.w=5 FFE400.w=8000 FFE500.w=1 FFE600.w=2
 * @mutant foe < 0xFFE700u => foe < 0xFFE600u
 * @mutant flags & 1u => flags & 2u
 * @mutant | 0x10u => | 0x20u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(01FDEA) {
    sor3_foes_end_1fdea(in->a[0]);
    return true;
}
