/* Batch 64, cold: the start of the bad ending, and the player in it. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_CTRL = 0xC00004 };

/* @routine $0087C6
 * Clear 53 objects and the 16 bytes at $FFF910, and load the ending's tiles, maps and palettes: the player's
 * by $FFFF1E, or $FFFF1F with $FFFF22 set. */
void sor1_credits_load(void) {
    uint32_t at = 0xFFB800u;
    for (uint32_t i = 0; i < 53u; i++) at = sor1_fill128(at, 0u);
    sor1_sound_queue(0x8Fu);
    sor1_fill16(0xFFF910u, 0u);
    sor1_w16(0xFFFF06u, 3u);
    sor1_w16(0xFFE000u, 1u);
    sor1_tiles_unpack(0x2726u);
    sor1_kosinski(0x0389A0u, 0xFF7000u);
    sor1_dev_write(VDP_CTRL, 0x78000003u, 4u);
    uint32_t tile = 0xFF7000u;
    for (uint32_t i = 0; i < 50u; i++) tile = sor1_tile_send(tile);
    const uint16_t player = sor1_r8(sor1_r8(0xFFFF22u) != 0u ? 0xFFFF1Fu : 0xFFFF1Eu);
    sor1_w16(0xFFF90Cu, player);
    sor1_kosinski(0x01F596u, 0xFF8000u);
    sor1_tilemaps(2u);
    sor1_palette_full(0x01F922u);
    sor1_palette_full(sor1_be32(sor1_data(0x008884u + player * 4u, 4u)));
    sor1_w16(0xFFFB0Cu, 0x40u);
    sor1_w8(0xFFB900u, 4u);
}

enum { STATE = 0x30, COUNT = 0xFFF91C };

static void next_state(uint32_t object) { sor1_w8(object + STATE, sor1_r8(object + STATE) + 1u); }

/* @inside $008E3E: by the player at $FFF90C: his animations at $008E62, his place at $008E6E. */
static void credits_man_start(uint32_t object) {
    const uint32_t player = sor1_r16(0xFFF90Cu) * 4u;
    const uint8_t *place = sor1_data(0x008E6Eu + player, 4u);
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 2u);
    sor1_w16(object + 0x10u, sor1_be16(place));
    sor1_w16(object + 0x18u, sor1_be16(place + 2));
    sor1_state_next_0(object, sor1_be32(sor1_data(0x008E62u + player, 4u)), 0x4100u);
}

/* @inside $008E7C */
static void credits_man_act(uint32_t object) {
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 4u);
    sor1_w8(COUNT, 0x5Au);
    next_state(object);
    sor1_animation_start(object, sor1_r32(object + 4u), 2u);
}

/* @inside $008E96 */
static void credits_man_end(uint32_t object) {
    const uint8_t left = (uint8_t)(sor1_r8(COUNT) - 1u);
    sor1_w8(COUNT, left);
    if (left != 0u) return;
    sor1_w16(0xFFF910u, (uint16_t)(sor1_r16(0xFFF910u) + 2u));
    next_state(object);
    sor1_animation_start(object, sor1_r32(object + 4u), 0u);
}

/* @routine $008E2C
 * The player in the bad ending: he stands until his state is set to 2, moves for $5A frames,
 * then takes the ending ($FFF910) a step on. */
void sor1_credits_man(uint32_t object) {
    switch (sor1_r8(object + STATE)) {
    case 0u: credits_man_start(object); break;
    case 2u: credits_man_act(object); break;
    case 3u: credits_man_end(object); break;
    default: break;
    }
}
