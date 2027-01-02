/*
 * Callers read: $011302, the carry; it sets D0 anew.
 * @returns C
 * @try D0.w=DF00 FFDF0C.w=0..C/2 FFDF0E.w=5C..5D
 * @try D0.w=E000 FFE00C.w=2 FFE00E.w=48..4B
 * @try D0.w=E000 FFE00C.w=6 FFE00E.w=4A..68/2 FFE080.l=7FFFFF00
 * @try D0.w=E002 FFE00C.w=4 FFE00E.w=5C
 * @try D0.w=E100 FFE10C.w=4 FFE10E.w=5C
 * @mutant player > 0xFFFFE000u => player >= 0xFFFFE000u
 * @mutant frame < 0x4Au => frame <= 0x4Au
 * @mutant & ~1u; => & ~0u;
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011318) {
    return sor3_points_by_11318((uint32_t)(int16_t)in->d[0]) == sor3_flag(ref, 'C');
}
