/*
 * @try D4.w=F000
 * @mutant cell != 1u => cell > 1u
 * @mutant 0x8070u => 0x8071u
 * @mutant vram + 2u => vram + 4u
 * @mutant + 0x64u => + 0x66u
 * @mutant row < 4u => row < 3u
 * @mutant column < 14u => column < 13u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(007458) {
    sor3_sign_007458((uint16_t)in->d[4], in->a[2]);
    return true;
}
