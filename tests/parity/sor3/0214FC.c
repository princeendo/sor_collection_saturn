/*
 * @try FFF644.w=0..3 FFF646.w=? FFF648.l=? FFF64C.w=? FFF64E.w=?
 * @try FFF644.w=1..2 FFF646.w=FFFE FFF64E.w=8001 FFF648.l=FFFFFFFF FFF64C.w=FFFF
 * @try FFF644.w=8001 FFF646.w=200 FFF648.l=FF7FFF FFF64C.w=3FFF..4000
 * @mutant left == 1u => left == 2u
 * @mutant to >> 14 => to >> 15
 * @mutant bytes >> 9 => bytes >> 8
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(0214FC) {
    sor3_strip_next_214fc();
    return true;
}
