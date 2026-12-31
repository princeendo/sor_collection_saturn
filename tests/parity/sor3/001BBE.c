/*
 * @mutant + 8u) & 0xF8u => + 8u) & 0x78u
 * @mutant ^ 0x0800u => 
 * @mutant px >= 0x1C0u => px > 0x1C0u
 * @try FFF606.w=4F..50 A3.l=FFFFF478..FFFFF480/8
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001BBE) {
    sor3_sprites_flipped(in->a[0], in->a[1], (in->d[5] & 0xFFFFu) + 1u, (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}
