/* Batch 71, cold: objects of the opening and the title, that fade colours, scroll and draw. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_CTRL = 0xC00004 };

static uint16_t count_down(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left;
}

/* The object's time (+$66) is over: it is cleared. */
static bool over(uint32_t object) {
    if (count_down(object + 0x66u) != 0u) return false;
    sor1_object_clear_12b02(object);
    return true;
}

static void flags_set(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void state_set(uint32_t object, uint8_t state) { sor1_w8(object + 0x30u, state); }

static void steps_set(uint32_t object, uint8_t steps) {
    sor1_w8(object + 0x68u, steps);
    sor1_w8(object + 0x69u, steps);
}

static void fade_to(uint32_t object, uint32_t palette) { sor1_story_fade(object, sor1_story_palette(palette)); }

/* @inside $00B90A
 * As sor1_story_level(), the other way: `level` above 0 takes each part of a colour up to $E,
 * else down to its full value; a blue below $E on the way up ends no part below that either. Bit 0 of `skip` is the last colour's. */
static void bleach(uint32_t object, uint32_t line, int16_t level, uint16_t skip) {
    const uint8_t steps = sor1_r8(object + 0x69u);
    if (steps != 0u) {
        sor1_w8(object + 0x69u, steps != 1u ? (uint8_t)(steps - 1u) : sor1_r8(object + 0x68u));
        if (steps != 1u) return;
    }
    for (uint32_t i = 16u; i-- != 0u; skip >>= 1) {
        if ((skip & 1u) != 0u) continue;
        const uint32_t shown = 0xFFF400u + line * 32u + i * 2u;
        const uint16_t from = sor1_r16(shown), full = sor1_r16(shown + 0x80u);
        const bool white = level > 0 && (from >> 8) + level >= 14;
        uint16_t colour = 0u;
        for (uint32_t shift = 0; shift < 12u; shift += 4u) {
            int32_t part = (shift == 8u ? from >> 8 : (from >> shift) & 15) + level;
            const int32_t least = (full >> shift) & 15;
            if (part < 0) part = 0;
            if (level > 0 && part > 14) part = 14;
            if (!white && part < least) part = least;
            colour = (uint16_t)(colour + (part << shift));
        }
        sor1_w16(shown, colour);
    }
    sor1_w8(0xFFFA01u, 1u);
}

/* @routine $00D08E
 * Plane B goes 8 pixels a call to the left, until the time is over. */
void sor1_story_b_left(uint32_t object) {
    if (over(object)) return;
    flags_set(object, 1u);
    sor1_scroll_b_add(0xFFF8u, 0x00DF0000u);
}

/* @routine $00D0AC
 * Plane A and the objects of types $6E and $6F in group 2 go 10 pixels to the right, four times. */
void sor1_story_a_right(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        uint32_t other;
        flags_set(object, 1u);
        (void)sor1_object_find(2u, 0x6Eu, &other);
        sor1_w16(object + 0x50u, (uint16_t)other);
        (void)sor1_object_find(2u, 0x6Fu, &other);
        sor1_w16(object + 0x52u, (uint16_t)other);
        sor1_w16(object + 0x54u, 4u);
        state_set(object, 1u);
    }
    if (count_down(object + 0x54u) == 0xFFFFu) {
        sor1_object_clear_12b02(object);
        return;
    }
    for (uint32_t i = 0x50u; i < 0x54u; i += 2u) {
        const uint32_t x = (0xFF0000u | sor1_r16(object + i)) + 0x10u;
        sor1_w16(x, (uint16_t)(sor1_r16(x) + 0x0Au));
    }
    sor1_scroll_a_add(0x0Au, 0x00DF0000u);
}

/* @routine $00D112
 * Palette line 1 comes up to story palette 7, until the time is over. */
void sor1_story_line_1_up(uint32_t object) {
    if (over(object)) return;
    if (sor1_r8(object + 0x30u) == 0u) {
        flags_set(object, 1u);
        sor1_w8(object + 0x68u, 6u);
        fade_to(object, 7u);
        state_set(object, 1u);
        return;
    }
    sor1_story_level(object, 1u, 1, 0u);
}

static void lines_clear(void) {
    for (uint32_t i = 0; i < 8u; i++) (void)sor1_fill128(0xFF5E00u + i * 0x80u, 0u);
}

/* @routine $00D150
 * Clear the planes and the colours, then draw story maps 1 and 0, and bring palette line 1
 * up, until the time is over. */
void sor1_story_scene(uint32_t object) {
    if (over(object)) return;
    switch (sor1_r8(object + 0x30u)) {
    case 0:
        flags_set(object, 1u);
        sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
        sor1_planes_clear();
        sor1_palettes_clear();
        sor1_w8(0xFFFA01u, 1u);
        sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
        state_set(object, 1u);
        return;
    case 1:
        sor1_dev_write(VDP_CTRL, 0x9011u, 2u);
        sor1_story_map(1u, 0x20D6u, 0x00800000u);
        sor1_story_map(0u, 0x20D6u, 0x00800000u);
        sor1_w16(0xFFE00Eu, 0u);
        sor1_w16(0xFFE10Eu, 0u);
        lines_clear();
        sor1_w8(object + 0x68u, 4u);
        fade_to(object, 7u);
        fade_to(object, 15u);
        state_set(object, 2u);
        return;
    case 2: sor1_story_level(object, 1u, 1, 0u); return;
    default: sor1_outside_slice(0x00D162u); return;
    }
}

/* @routine $00D210
 * Palette line 1 goes down until the time is over; then the planes and line 0 are cleared,
 * and story maps 7 to 2 drawn. */
void sor1_story_scene_end(uint32_t object) {
    if (count_down(object + 0x66u) == 0u) state_set(object, 2u);
    switch (sor1_r8(object + 0x30u)) {
    case 0:
        flags_set(object, 1u);
        steps_set(object, 2u);
        state_set(object, 1u);
        return;
    case 1: sor1_story_level(object, 1u, -1, 0u); return;
    case 2:
        sor1_palette_line_clear(0u);
        sor1_planes_clear();
        sor1_dev_write(VDP_CTRL, 0x9003u, 2u);
        lines_clear();
        state_set(object, 3u);
        return;
    case 3:
        for (uint32_t map = 7u; map > 1u; map--) sor1_story_map(map, 0x814Du, 0x01000000u);
        sor1_object_clear_12b02(object);
        return;
    default: sor1_outside_slice(0x00D224u); return;
    }
}

/* @routine $00D2A4
 * After $60 calls, two colours of line 1 change every 16, until the time is over: the pair at
 * +$58 (0 to 5) times 4 in the words at $03F53E, with the first word as its second from 3 on. */
void sor1_story_two_colours(uint32_t object) {
    sor1_w8(0xFFFA01u, 1u);
    if (over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_set(object, 1u);
        sor1_w16(object + 0x54u, 0x60u);
        state_set(object, 1u);
    }
    const uint16_t left = count_down(object + 0x54u);
    if (state < 2u) {
        if (left == 0u) state_set(object, 2u);
        return;
    }
    if ((left & 0x0Fu) != 0x0Fu) return;
    uint8_t pair = (uint8_t)(sor1_r8(object + 0x58u) + 1u);
    if (pair >= 6u) pair = 0u;
    sor1_w8(object + 0x58u, pair);
    const uint32_t at = pair * 4u;
    sor1_w16(0xFFF43Au, sor1_be16(sor1_data(0x03F53Eu + at, 2u)));
    sor1_w16(0xFFF43Cu, sor1_be16(sor1_data(0x03F53Eu + (at + 2u < 12u ? at + 2u : 0u), 2u)));
}

/* A sprite at X $48, height $88, of the animation at $03A300: frame `frame`. */
static void sprite(uint32_t object, uint16_t tile, uint8_t frame) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 1u) return;
    if (state == 2u) {
        sor1_object_clear_12b02(object);
        return;
    }
    if (state != 0u) {
        sor1_outside_slice(0x00D334u);
        return;
    }
    flags_set(object, 0x0Au);
    sor1_w16(object + 0x18u, 0x88u);
    sor1_w16(object + 0x10u, 0x48u);
    sor1_state_next_0(object, 0x03A300u, tile);
    sor1_w8(object + 0x0Au, frame);
}

/* @routine $00D32C
 * A still sprite, in palette line 1, at the first frame. */
void sor1_story_sprite_1(uint32_t object) { sprite(object, 0x215Du, 0u); }

/* @routine $00D362
 * The same in line 2, at the second frame. */
void sor1_story_sprite_2(uint32_t object) { sprite(object, 0x415Du, 1u); }

/* @routine $00D39C
 * The same in line 3, at the third frame. */
void sor1_story_sprite_3(uint32_t object) { sprite(object, 0x615Du, 2u); }

/* A palette line goes white for $3F calls, then to its new full colours, until the time is
 * over. True at the change, which back() does. */
static bool flash(uint32_t object, uint32_t line, uint8_t steps) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_set(object, 1u);
        steps_set(object, steps);
        sor1_w16(object + 0x54u, 0x40u);
        state_set(object, 1u);
        return false;
    }
    if (state > 2u) {
        sor1_outside_slice(0x00D3E8u);
        return false;
    }
    if (state == 1u && count_down(object + 0x54u) == 0u) {
        return true;
    }
    bleach(object, line, state == 1u ? 1 : -1, 0u);
    return false;
}

static void back(uint32_t object, uint8_t steps, uint32_t palette) {
    sor1_w8(object + 0x68u, steps);
    fade_to(object, palette);
    state_set(object, 2u);
}

/* @routine $00D3D6
 * Palette line 2 goes white and comes back as story palette 9. */
void sor1_story_flash_2(uint32_t object) {
    if (!over(object) && flash(object, 2u, 4u)) back(object, 4u, 9u);
}

/* @routine $00D444
 * Palette line 3 goes white and comes back as story palette 10. */
void sor1_story_flash_3(uint32_t object) {
    if (!over(object) && flash(object, 3u, 4u)) back(object, 4u, 10u);
}

/* @routine $00D4B2
 * Palette line 1 goes white and comes back as story palettes 7 and 15; at the change plane B
 * goes back to scroll 0, with a frame's wait for the VBlank's work of $FFFA0E, 4. */
void sor1_story_flash_1(uint32_t object) {
    if (over(object) || !flash(object, 1u, 2u)) return;
    sor1_scroll_set(1u, 0x00DF0000u);
    sor1_w8(0xFFFA0Eu, 4u);
    sor1_frame_wait();
    sor1_w8(0xFFFA0Eu, 0u);
    back(object, 2u, 7u);
    fade_to(object, 15u);
}

/* @routine $00D548
 * The last colour of line 0 goes white with a sound, for 15 calls, and comes to story palette
 * 13's in $3F; then the object is cleared. */
void sor1_story_flash_0(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0:
        sor1_sound_queue(0xABu);
        flags_set(object, 1u);
        steps_set(object, 1u);
        sor1_w16(object + 0x54u, 0x10u);
        state_set(object, 1u);
        return;
    case 1:
        if (count_down(object + 0x54u) != 0u) {
            bleach(object, 0u, 1, 0xFFFEu);
            return;
        }
        sor1_w8(object + 0x68u, 4u);
        fade_to(object, 13u);
        sor1_w16(object + 0x54u, 0x40u);
        state_set(object, 2u);
        return;
    case 2:
        if (count_down(object + 0x54u) != 0u) bleach(object, 0u, -1, 0xFFFEu);
        else sor1_object_clear_12b02(object);
        return;
    default: sor1_outside_slice(0x00D550u); return;
    }
}
