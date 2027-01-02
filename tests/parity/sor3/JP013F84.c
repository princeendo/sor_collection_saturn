/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0u, LOWER => 0u, UPPER
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP013F84) {
    sor3_jp_picture_13f84();
    return true;
}
