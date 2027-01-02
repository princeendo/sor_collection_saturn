/*
 * Callers read: nothing, as with JP $013F2E.
 * @try FFF694.l=12345678 FFF68A.w=0..3
 * @mutant 0x0Eu => 0x0Fu
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013FFE) {
    sor3_jp_picture_13ffe();
    return true;
}
