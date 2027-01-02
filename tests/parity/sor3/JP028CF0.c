/*
 * No route ran it.
 * Only JP $028B5A calls it, three times; it sets D0 before it reads it.
 * @try from 01A7A0 A0+68.w=7E..80
 * @try from 01A7A0 A0+68.w=FE..100
 * @try from 01A7A0 A0+68.w=FFFF
 * @mutant 0x80u => 0x100u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP028CF0) {
    sor3_jp_sway(in->a[0]);
    return true;
}
