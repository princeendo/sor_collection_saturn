/*
 * Callers read: nothing; at $0418B0 D0 has a word loaded before, of which the low four bits count.
 * @try FFF516.b=0..4
 * @try FFF516.b=3 FFDF4C.l=1234567 FFE04C.l=89ABCDE FFDF80.l=C000 FFE080.l=C100
 * @mutant players != 3u => players < 3u
 * @mutant players == 2u ? => players >= 2u ?
 * @mutant player += 0x100u => player += 0x200u
 * @mutant player + 0x4Cu, 0u => player + 0x4Cu, 1u
 * @mutant + bonus => - bonus
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(0050B2) {
    sor3_bonus_all_0050b2();
    return true;
}
