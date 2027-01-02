/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0x24u => 0x25u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014140) {
    sor3_jp_picture_14140();
    return true;
}
