/* Parts that no recorded route saw leave. */
#include "sor3_b031.h"

#include "sor3_b013.h"
#include "sor3_b014.h"

SOR3_COLD_CODE

/* @routine $027C88
 * @routine $027DE8 */
void sor3_part_end_27c88(uint32_t object) {
    sor3_part_end_23328(object);
}

/* @routine $027CC6
 * @routine JP $028DE0
 * Out of the picture, it is gone: in the USA $50 beyond the side to which it flies, in Japan
 * beyond either. The original asks $022FE0 first, which changes nothing. */
unsigned sor3_flown_out_27cc6(uint32_t object) {
    const uint16_t x = (uint16_t)(sor3_r16(object + 0x40u) - sor3_r16(0xFFF710));
    if (sor3_edition == SOR3_JP) {
        if (x > 0xFFB0u || x < 0x190u) return 0u;
    } else if (x < ((sor3_r32(object + 0x50u) & 0x80000000u) != 0u ? 0xFFB0u : 0x190u)) {
        return 0u;
    }
    sor3_part_end_23328(object);
    return 1u;
}

/* @routine JP $028FAC
 * From the place of the one it belongs to. */
void sor3_jp_part_drop_28fac(uint32_t object) {
    const uint32_t other = sor3_r16_address(object + 0x70u);
    sor3_w32(object + 0x40u, sor3_r32(other + 0x40u));
    sor3_w32(object + 0x44u, sor3_r32(other + 0x44u));
    sor3_jp_part_drop(object);
}
