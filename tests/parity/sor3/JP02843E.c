/*
 * No route ran it.
 * Only JP $028352 calls it, four times; it sets D0 or D1 before it reads them.
 * @try from 01A7A0 FFF710.w=26..29
 * @try from 01A7A0 FFF710.w=7FFF..8001
 * @mutant 0x28u => 0x29u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP02843E) {
    sor3_jp_enter_left(in->a[0]);
    return true;
}
