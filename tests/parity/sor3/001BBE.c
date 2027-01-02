/*
 * @returns A3
 * @fixed 001BBE the count goes with A3, the place in the list, which the C takes from it
 * @fixed 001C06 the same
 * @try D2.w=140..240 D3.w=100
 * @try D2.w=0..100 D3.w=100
 * @try D2.w=100 D3.w=20..200
 * @mutant + 8u) & 0xF8u => + 8u) & 0xF0u
 * @mutant ^ 0x0800u =>
 * @mutant px >= 0x1C0u => px > 0x1C0u
 * @try FFF606.w=4F A3.l=FFFFF478
 * @try FFF606.w=50 A3.l=FFFFF480
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001BBE) {
    sor3_sprites_flipped(in->a[0], in->a[1], (in->d[5] & 0xFFFFu) + 1u, (uint16_t)in->d[2], (uint16_t)in->d[3]);
    /* The C takes the place in the list from the count. */
    return (ref->end.a[3] & 0xFFFFFFu) == 0xFFF200u + 8u * sor3_r16(0xFFF606);
}
