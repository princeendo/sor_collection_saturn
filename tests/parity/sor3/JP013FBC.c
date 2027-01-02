/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0u, UPPER => 0u, LOWER
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013FBC) {
    sor3_jp_picture_13fbc();
    return true;
}
