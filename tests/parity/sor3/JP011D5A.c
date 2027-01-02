/*
 * @try A0+38.l=12345678 A0+3C.l=9ABCDEF0
 * @mutant object + 0x3Cu => object + 0x38u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(JP011D5A) {
    sor3_jp_still_11d5a(in->a[0]);
    return true;
}
