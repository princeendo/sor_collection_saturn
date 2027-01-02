/*
 * Callers read: nothing, as with JP $013F2E. No route ran it.
 * @try from JP013FF4 D0.l=0
 * @mutant 0x2Eu => 0x2Du
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP01402E) {
    sor3_jp_picture_1402e();
    return true;
}
