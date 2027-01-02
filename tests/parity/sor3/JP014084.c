/*
 * Callers read: nothing, as with JP $013F2E.
 * @try FFF527.b=0..80/80 FFF694.l=12345678 FFF690.l=89ABCDEF FFF68A.w=0..2
 * @mutant sor3_r8(DONE) == 0u => sor3_r8(DONE) != 0u
 * @mutant 0x44A80003u => 0x44AA0003u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014084) {
    sor3_jp_picture_14084();
    return true;
}
