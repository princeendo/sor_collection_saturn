/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0x25u => 0x24u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013FF4) {
    sor3_jp_picture_13ff4();
    return true;
}
