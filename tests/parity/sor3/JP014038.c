/*
 * Callers read: nothing, as with JP $013F2E.
 * @mutant 0x440A0003u => 0x440C0003u
 * @mutant 0x640A0003u, 0x0Eu, 0x1Eu => 0x640A0003u, 0x0Eu, 0x1Du
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014038) {
    sor3_jp_picture_14038();
    return true;
}
