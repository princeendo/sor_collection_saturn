/*
 * @try FF0000.l=1234A345 FF0004.l=56786789
 * @mutant 0x9FFFu => 0xBFFFu
 * @mutant cell >> 13 & 3u => cell >> 13 & 1u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031C7E) {
    sor3_map_lines(in->a[1]);
    return true;
}
