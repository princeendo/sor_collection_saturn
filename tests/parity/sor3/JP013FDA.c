/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0x1Bu => 0x1Au
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013FDA) {
    sor3_jp_picture_13fda();
    return true;
}
