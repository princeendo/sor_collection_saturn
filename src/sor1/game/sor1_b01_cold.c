/* Batch 1, the entries no route runs while a stage loads or plays. */
#include "sor1_game.h"
SOR1_COLD_CODE

/* @routine $01199E
 * The options' defaults. */
void sor1_options_default(void) {
    sor1_w16(0xFFFF1Au, 3u);
    sor1_w16(0xFFFF1Cu, 3u);
}

/* @routine $008F98
 * One frame of the fade: a window of 22 bytes on the colours at $07224C moves back a
 * word every fourth frame. The caller reads D0, the place left: 0 at the end. */
uint16_t sor1_palette_slide(void) {
    sor1_w16(0xFFFB00u, (uint16_t)(sor1_r16(0xFFFB00u) + 1u));
    if ((sor1_r16(0xFFFB00u) & 3u) == 0u) sor1_w16(0xFFFB02u, (uint16_t)(sor1_r16(0xFFFB02u) - 2u));
    sor1_w8(0xFFFA01u, 1u);
    const uint16_t place = sor1_r16(0xFFFB02u);
    const uint8_t *from = sor1_data(0x07224Cu + (uint32_t)(int32_t)(int16_t)place, 22u);
    for (uint32_t i = 0; i < 22u; i += 2u) sor1_w16(0xFFF404u + i, sor1_be16(from + i));
    return place;
}
