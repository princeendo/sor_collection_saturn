/* Batch 20, the entries no route runs while a stage loads or plays. */
#include "sor1_game.h"
SOR1_COLD_CODE

/* @routine $012832
 * Unpack the words at $012842 to $FFFF4A, once when the game starts. */
void sor1_table_ff4a(void) { sor1_enigma(0x012842u, 0xFFFF4Au, 0u); }

/* @routine $00B82C
 * The colours at `colours` as the full palette, and begin to count an object's fade steps
 * (+$69) from the whole of +$68. */
void sor1_story_fade(uint32_t object, uint32_t colours) {
    sor1_palette_full(colours);
    sor1_w8(object + 0x69u, sor1_r8(object + 0x68u));
}

/* @routine $00C58C
 * An object that turns 12 colours of the palette ($FFF402), by its state (+$30): 0 sets it
 * up and goes on as 1, which takes the next of three sets at $03F556 (+$58) every 5 calls
 * (+$54); after the third, 2 holds for 60, then 1 again. */
void sor1_colours_turn(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        sor1_w8(object + 1u, sor1_r8(object + 1u) | 1u);
        sor1_w16(object + 0x54u, 5u);
        sor1_w8(object + 0x30u, 1u);
    }
    const uint16_t left = (uint16_t)(sor1_r16(object + 0x54u) - 1u);
    sor1_w16(object + 0x54u, left);
    if (left != 0u) return;
    sor1_w16(object + 0x54u, 5u);
    if (state == 2u) {
        sor1_w8(object + 0x30u, 1u);
        return;
    }
    const uint8_t set = sor1_r8(object + 0x58u);
    if (set < 3u) {
        sor1_w8(object + 0x58u, (uint8_t)(set + 1u));
        const uint8_t *colours = sor1_data(0x03F556u + set * 24u, 24u);
        for (uint32_t i = 0; i < 24u; i += 4u) sor1_w32(0xFFF402u + i, sor1_be32(colours + i));
        sor1_w8(0xFFFA01u, 1u);
    } else {
        sor1_w8(object + 0x58u, 0u);
        sor1_w16(object + 0x54u, 60u);
        sor1_w8(object + 0x30u, 2u);
    }
}

/* @routine $001BDC
 * An object of the select screens, by +$5C: when it is set and the state (+$30) is under
 * 6, state 6 and its animation $18; when it is clear and the state is 6 or more, back to
 * state 2, animation 0, at height $C0. Each animation is 2 on but for character 1
 * (+$50). Either change makes a sound. */
void sor1_select_change(uint32_t object) {
    const bool on = sor1_r8(object + 0x5Cu) != 0u;
    if (on == (sor1_r8(object + 0x30u) >= 6u)) return;
    if (!on) {
        sor1_w32(object + 0x24u, 0u);
        sor1_w16(object + 0x18u, 0x00C0u);
    }
    sor1_w8(object + 0x30u, on ? 6u : 2u);
    sor1_animation_own(object, (uint16_t)((on ? 0x18u : 0u) + (sor1_r8(object + 0x50u) == 1u ? 0u : 2u)));
    sor1_sound_queue(0xA6u);
}

/* @routine $00A8B8
 * Up to four blocks of one-byte cells (sor1_byte_map_block()), one a byte of `list`, the
 * low byte first: a number in the table at $00A8DA, from 1; 0 is none. Callers read
 * nothing back. */
void sor1_byte_maps(uint32_t list) {
    for (uint32_t i = 0; i < 4u; i++, list >>= 8) {
        const uint32_t block = list & 0xFFu;
        if (block != 0u) sor1_byte_map_block(sor1_be32(sor1_data(0x00A8D6u + block * 4u, 4u)));
    }
}
