/*
 * @returns A3
 * @fixed 001B48 the count goes with A3, the place in the list, which the C takes from it
 * @fixed 001B80 the same
 * @try D2.w=0..100 D3.w=100
 * @try D2.w=100..200 D3.w=100
 * @try D2.w=100 D3.w=0..200
 * @mutant px < 0x60 => px < 0x61
 * @mutant py > 0x170 => py > 0x16F
 * @mutant py < 0x60 => py <= 0x60
 * @mutant px > 0x1C0 => px >= 0x1C0
 * @mutant count != 0u && => count > 1u &&
 * @try FFF606.w=4F A3.l=FFFFF478
 * @try FFF606.w=50 A3.l=FFFFF480
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001B48) {
    sor3_sprites(in->a[0], in->a[1], (in->d[5] & 0xFFFFu) + 1u, (uint16_t)in->d[2], (uint16_t)in->d[3]);
    /* The C takes the place in the list from the count. */
    return (ref->end.a[3] & 0xFFFFFFu) == 0xFFF200u + 8u * sor3_r16(0xFFF606);
}
