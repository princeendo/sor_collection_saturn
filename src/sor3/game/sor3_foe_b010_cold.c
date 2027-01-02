/* States that no recorded game has reached. */
#include "sor3_b010.h"

SOR3_COLD_CODE

enum { BRAKE = 3 << 12 };

/* @routine $0189AA
 * The speed along +$C2 loses 3/16 a frame; go on when its whole part is 0. */
void sor3_foe_189aa(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0xC2u);
    sor3_w32(object + 0x50u, speed);
    sor3_w32(object + 0xC2u, (sor3_r8(object + 0x0Fu) & 1u) != 0u ? speed - BRAKE : speed + BRAKE);
    if (sor3_r16(object + 0xC2u) != 0u) return;
    sor3_w16(object + 0xD0u, 0x14u);
    sor3_w16(object, 0x2Eu);
}

/* @routine $019C54
 * @routine $019C56
 * Nothing. */
void sor3_foe_19c54(uint32_t object) { (void)object; }
