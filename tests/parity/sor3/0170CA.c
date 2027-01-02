/*
 * @returns A1 A2
 * @try D0.w=0..3
 * @try D0.w=1FF..201
 * @mutant done += n => done += n + 4u
 * @mutant set != 0u => set == 0xFFu
 * @mutant 0xF0u) != 0u ? 0xF0u => 0xF0u) != 0u ? 0xE0u
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(0170CA) {
    const uint32_t size = sor3_tiles_mask_170ca(in->a[1], in->a[2], (uint16_t)in->d[0]);
    return ref->end.a[1] == in->a[1] + size && ref->end.a[2] == in->a[2] + size;
}
