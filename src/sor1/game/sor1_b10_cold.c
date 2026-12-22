/* Batch 10, the entries no route runs while a stage loads or plays. */
#include "sor1_game.h"
SOR1_COLD_CODE

/* @inside $00B85A
 * Every +$68 calls (counted at +$69), all four palette lines two steps darker. */
static void darken(uint32_t object) {
    uint8_t left = sor1_r8(object + 0x69u);
    if (left != 0u) {
        left--;
        sor1_w8(object + 0x69u, left != 0u ? left : sor1_r8(object + 0x68u));
        if (left != 0u) return;
    }
    for (uint32_t line = 4u; line-- != 0u;) sor1_palette_level(line, -2, 0u);
}

/* @routine $00D5C8
 * An object that fades the palette to black: state 0 (+$30) sets it up, state 1 darkens
 * for 15 calls (+$54), then sets +$58. */
void sor1_story_darken(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        sor1_w8(object + 1u, sor1_r8(object + 1u) | 1u);
        sor1_w8(object + 0x68u, 1u);
        sor1_w8(object + 0x69u, 1u);
        sor1_w16(object + 0x54u, 0x10u);
        sor1_w8(object + 0x30u, 1u);
        return;
    }
    const uint16_t left = (uint16_t)(sor1_r16(object + 0x54u) - 1u);
    sor1_w16(object + 0x54u, left);
    if (left != 0u) {
        darken(object);
    } else {
        sor1_w8(object + 0x58u, 1u);
    }
}

/* @routine $00B7F8
 * Clear VRAM $C000-$FFFF. */
void sor1_planes_clear(void) {
    sor1_dev_write(0xC00004u, 0x40000003u, 4u);
    for (uint32_t i = 0; i < 128u; i++) sor1_vdp_fill(0u);
}

/* @routine $0080DC
 * A block of one-byte cells: the VDP command, the last column, the last row, the number
 * added to each cell, then the cells. */
void sor1_byte_map_block(uint32_t block) {
    const uint8_t *head = sor1_data(block, 10u);
    sor1_byte_map_add(block + 10u, sor1_be32(head), sor1_be16(head + 4), sor1_be16(head + 6), sor1_be16(head + 8));
}

/* @routine $001C2E
 * Start animation `offset` of an object's own table (+4), with the frame time by its
 * kind, and have its cells sent (+$51). */
void sor1_animation_own(uint32_t object, uint16_t offset) {
    sor1_animation_start(object, sor1_r32(object + 4u), offset);
    sor1_frame_time(object);
    sor1_w8(object + 0x51u, 1u);
}
