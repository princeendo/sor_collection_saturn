/* Batch 45, cold: the start of the menu 1 PLAYER, 2 PLAYERS, OPTIONS. */
#include "sor1_game.h"
SOR1_COLD_CODE

/* @routine $000FE2
 * A jump to $00B1D6. */
void sor1_state_next_0_fe2(uint32_t object, uint32_t animations, uint16_t tile) { sor1_state_next_0(object, animations, tile); }

/* @routine $000FE8
 * Scene 1 ($FFFF06): its tiles, the first player's object cleared, the menu's three lines of ten cells at
 * $001060 (each with its VDP command), and its palette and $FFFA09 by $FFFC0A. */
void sor1_menu_start(void) {
    sor1_w8(0xFFFA7Bu, 0u);
    sor1_w16(0xFFFF06u, 1u);
    sor1_w16(0xFFE000u, 3u);
    sor1_tiles_unpack(2u);
    sor1_w16(0xFFFB0Eu, 0u);
    sor1_object_clear(0xFFB800u);
    uint32_t text = 0x001060u;
    for (uint32_t line = 0u; line < 3u; line++) {
        const uint32_t command = sor1_be32(sor1_data(text, 4u));
        text = sor1_text_send(text + 4u, command, line == 1u ? 0x2000u : 0u, 9u);
    }
    sor1_w16(0xFFFB0Cu, 0x40u);
    const bool other = sor1_r8(0xFFFC0Au) != 0u;
    sor1_palette_full(other ? 0x072684u : 0x07267Cu);
    sor1_w8(0xFFFA09u, other ? 1u : 3u);
}
