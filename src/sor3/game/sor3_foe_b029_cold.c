/* Two states of enemies that no recorded route reached. */
#include "sor3_b029.h"

SOR3_COLD_CODE

/* @routine $020DC8
 * In the air for a while, then as at the start. */
void sor3_foe_drops_in_20dc8(uint32_t object) {
    sor3_w32(object + 0x3Cu, 0xFFF00000u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if (left == 0u) {
        sor3_foe_again_2045e(object);
        return;
    }
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    sor3_w32(object + 0x54u, sor3_r32(object + 0x4Cu));
}

/* @routine $0217C8 */
void sor3_wall_hit_217c8(uint32_t object) {
    sor3_hit_wall_2162c(object);
    sor3_w16(object + 0x0Eu, 8u);
    sor3_w8(object + 0x7Cu, 0u);
    sor3_w8(object + 0x7Eu, 4u);
    sor3_w16(object, 0x0Au);
}
