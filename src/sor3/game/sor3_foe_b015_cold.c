/* Two states that no route came to. */
#include "sor3_b015.h"
SOR3_COLD_CODE

/* @routine $02D07E
 * Fly on and fall, $4000 faster each frame, until it is on the ground. */
void sor3_foe_falls_2d07e(uint32_t object) {
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    const uint32_t speed = sor3_r32(object + 0x4Cu);
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    sor3_w32(object + 0x3Cu, height);
    sor3_w32(object + 0x4Cu, speed + (16u << 10));
    if ((height & 0x80000000u) != 0u) return;
    sor3_w32(object + 0x50u, 0u);
    sor3_w32(object + 0x54u, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w16(object, 6u);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 2u);
}

/* @routine $02D894
 * Nothing. */
void sor3_foe_2d894(uint32_t object) { (void)object; }
