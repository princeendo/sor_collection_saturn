/*
 * @mutant px < 0x60 => px < 0x61
 * @mutant py > 0x170 => py > 0x16F
 * @mutant count != 0u && => count > 1u &&
 * @try FFF606.w=4F..50 A3.l=FFFFF478..FFFFF480/8
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001B48) {
    sor3_sprites(in->a[0], in->a[1], (in->d[5] & 0xFFFFu) + 1u, (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}
