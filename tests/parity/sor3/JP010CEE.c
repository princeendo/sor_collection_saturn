/*
 * No result. Only the left-over list at JP $008ECE has this row, and nothing leads to that
 * list. What its callers ($007DDA, $0486AE: JP $008B08, $049066) do after any state's routine:
 * they read A0 and D7, which this row leaves alone; D0 is written first in JP $00DD46 and
 * JP $002C16, A1 in JP $002C16 and A2 in JP $00DD46.
 * @try from 011218 A0+5C.w=0..2 A0+C.w=0..6/2 A0+5A.b=7F..80
 * @try from 011218 A0+5C.w=8000 A0+C.w=0 A0+38.l=FFFE7FFF..FFFE8001 A0+58.b=7F..80
 * @try from 011218 A0+C.w=6 A0+38.l=FFFEBFFF..FFFEC001 A0+E.w=FFFE..FFFF
 * @try from 011218 A0+C.w=2 A0+38.l=7FFF0000
 * @mutant | 0x40u => | 0x42u
 * @mutant << 8 => << 7
 * @mutant left != 0u => left > 1u
 * @mutant == 0u) { => != 0u) {
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(JP010CEE) {
    sor3_jp_state_10cee(in->a[0]);
    return true;
}
