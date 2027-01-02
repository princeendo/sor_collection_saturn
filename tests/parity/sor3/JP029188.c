/*
 * No route ran it.
 * JP $028F90 calls it and falls into JP $028FAC, which ends with a jump here: that one sets A3 anew and
 * nobody reads D1. Both are in handler tables, and after a handler JP $002C16 sets what it reads.
 * @try from 01A7A0 A0+70.w=EE00 FFEE0E.w=0..1 A0+E.w=FFFE..FFFF
 * @mutant ? -0x14 : 0x14 => ? 0x14 : -0x14
 * @mutant -0x38 => -0x37
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP029188) {
    sor3_jp_part_drop(in->a[0]);
    return true;
}
