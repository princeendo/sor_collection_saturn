/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0x22u => 0x23u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP01407A) {
    sor3_jp_picture_1407a();
    return true;
}
