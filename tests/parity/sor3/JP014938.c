/*
 * @returns C
 * @try FFF684.w=0..8/2 FFF68A.w=FFFD
 * @try FFF684.w=8002..8006/2 FFF68A.w=1
 * @try FFF684.w=4..6/2 FFF68A.w=FFFC..FFFF FFF694.w=1
 * @try FFF684.w=4..6/2 FFF68A.w=0..3 FFF694.w=FFFF
 * @mutant ^ 2u => | 2u
 * @mutant (out & 0x8000u) != 0u => out == 0u
 * @mutant + 4u) => + 3u)
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014938) {
    return sor3_jp_slide_14938() == sor3_flag(ref, 'C');
}
