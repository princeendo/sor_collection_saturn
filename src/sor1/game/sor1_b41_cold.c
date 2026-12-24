/* Batch 41, cold: the title screen: what builds it, and its objects. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004, VERSION = 0xA10001 };

static void set_state(uint32_t object, uint8_t state) { sor1_w8(object + 0x30u, state); }
static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }

/* Count the word at `at` down; true at 0. */
static bool counted(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}

/* Make an object of kind `type` in `group`; a full group is not looked at, as in the original. */
static uint32_t make(uint32_t group, uint8_t type) {
    uint32_t object;
    (void)sor1_object_find(group, 0u, &object);
    sor1_w8(object, type);
    return object;
}

/* Bit 7 of the version register is clear on a Japanese console. */
static bool japanese(void) { return (sor1_dev_read(VERSION, 1u) & 0x80u) == 0u; }

static void palette(uint32_t index) { sor1_palette_load(sor1_story_palette(index)); }

static void planes_level(void) {
    sor1_w16(0xFFE00Eu, 0u);
    sor1_w16(0xFFE10Eu, 0u);
}

/* @inside $00B838
 * Every +$68 calls (counted at +$69; at each call if that is 0), palette line `line` with
 * `level` added, sor1_palette_level(). The original has another way for bit 15 of the line's
 * number, at $00B90A. */
void sor1_story_level(uint32_t object, uint8_t line, int16_t level, uint16_t skip) {
    uint8_t left = sor1_r8(object + 0x69u);
    if (left != 0u) {
        left--;
        sor1_w8(object + 0x69u, left != 0u ? left : sor1_r8(object + 0x68u));
        if (left != 0u) return;
    }
    sor1_palette_level(line, level, skip);
}

/* @routine $00B7D8
 * Clear line `line` of the shown palette and of the full one. */
void sor1_palette_line_clear(uint16_t line) {
    const uint32_t shown = 0xFFF400u + (uint32_t)(int32_t)(int16_t)(uint16_t)(line << 5);
    sor1_w8(0xFFFA01u, 1u);
    sor1_fill32(shown, 0u);
    sor1_fill32(shown + 0x80u, 0u);
}

/* @routine $00B818
 * Clear the players and the 39 objects after them. */
void sor1_objects_clear(void) {
    for (uint32_t object = 0xFFB800u; object < 0xFFCC80u; object += 0x80u) sor1_object_clear(object);
}

/* @routine $00B558
 * Build the whole title screen at once, with what the console's region changes: its palettes,
 * maps, and objects, which +$58 puts at their last places. */
void sor1_title_build(void) {
    sor1_planes_clear();
    sor1_dev_write(VDP_CTRL, 0x9011u, 2u);
    sor1_dev_write(VDP_CTRL, 0x46200000u, 4u);
    for (uint32_t tile = 0xFF2C00u; tile < 0xFF3080u;) tile = sor1_tile_send(tile);
    for (uint32_t i = 7u; i-- != 0u;) palette(sor1_data(0x00B5A0u + i, 1u)[0]);
    planes_level();
    sor1_scroll_set(0x00000001u, 0x00DF0000u);
    sor1_scroll_set(0x01880000u, 0x00DF0000u);
    for (uint32_t map = 2u; map-- != 0u;) sor1_story_map(map, 0x20D6u, 0x800000u);
    sor1_story_map(8u, 0xC39Au, 0x800000u);
    for (uint32_t map = 2u; map-- != 0u;) sor1_story_map(map + (japanese() ? 11u : 9u), 0x044Du, 0x800000u);
    const bool other_text = japanese();
    sor1_w8(make(0u, 0x8Eu) + 0x58u, other_text ? 1u : 0u);
    sor1_w8(make(2u, 0x6Eu) + 0x58u, 1u);
    sor1_w8(make(2u, 0x6Fu) + 0x58u, 1u);
    for (uint32_t i = 5u; i-- != 0u;) sor1_w8(make(1u, sor1_data(0x00B6D8u + i, 1u)[0]) + 0x58u, 1u);
    if (japanese()) {
        sor1_w8(make(1u, 0x80u) + 0x58u, 1u);
        (void)make(1u, 0x88u);
    } else {
        sor1_w8(make(1u, 0x75u) + 0x58u, 1u);
        sor1_w8(make(1u, 0x76u) + 0x58u, 1u);
    }
    sor1_w8(0xFFFA0Eu, 2u);
}

/* Set up an object of the title at (`x`, `y`) with frame `frame` of an animation of the table at
 * $03A300, and go to state 1. */
static void title_start(uint32_t object, uint16_t x, uint16_t y, uint16_t animation, uint16_t tile, uint8_t frame) {
    flags_on(object, 0x0Au);
    sor1_w16(object + 0x10u, x);
    sor1_w16(object + 0x18u, y);
    sor1_state_next(object, 0x03A300u, animation, tile);
    sor1_w8(object + 0x0Au, frame);
}

/* The speed (+$1C) and what it gains a call (+$5E); with +$58 the object is at its last X, `x`,
 * already, and done (state 2). */
static void slide_start(uint32_t object, uint32_t speed, uint32_t gain, uint16_t x) {
    sor1_w32(object + 0x1Cu, speed);
    sor1_w32(object + 0x5Eu, gain);
    if (sor1_r8(object + 0x58u) == 0u) return;
    sor1_w16(object + 0x10u, x);
    set_state(object, 2u);
}

static void slide_step(uint32_t object, bool past, uint16_t x) {
    if (past) {
        sor1_w16(object + 0x10u, x);
        set_state(object, 2u);
        return;
    }
    sor1_w32(object + 0x1Cu, sor1_r32(object + 0x1Cu) + sor1_r32(object + 0x5Eu));
    sor1_move(object);
}

/* State 1 of the three that slide right to X $58. */
static void slide_to_58(uint32_t object) { slide_step(object, (int16_t)sor1_r16(object + 0x10u) > 0x58, 0x58u); }

/* @routine $00C6E0
 * Kind $6E: slides in from the right to X $78, slower and slower, and stays. */
void sor1_title_6e(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        title_start(object, 0x140u, 0x90u, 2u, 0x422Fu, 0u);
        slide_start(object, 0xFFF60000u, 0x2800u, 0xA0u);
    } else if (state == 1u) {
        slide_step(object, (int16_t)sor1_r16(object + 0x10u) < 0x78, 0x78u);
    }
}

/* @routine $00C756
 * Kind $6F: slides in from the left to X $D0. */
void sor1_title_6f(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        title_start(object, 0u, 0x90u, 2u, 0x622Fu, 1u);
        slide_start(object, 0x000A0000u, 0xFFFFD000u, 0xF8u);
    } else if (state == 1u) {
        slide_step(object, (int16_t)sor1_r16(object + 0x10u) > 0xD0, 0xD0u);
    }
}

/* @routine $00C7D0
 * Kind $75: slides in from the left to X $58, at the top. */
void sor1_title_75(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        title_start(object, 0u, 0x18u, 6u, 0x04E6u, 0u);
        slide_start(object, 0x000A0000u, 0xFFFFD000u, 0x58u);
    } else if (state == 1u) {
        slide_to_58(object);
    }
}

/* @routine $00C846
 * Kind $76: the same, under it. */
void sor1_title_76(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        title_start(object, 0u, 0x28u, 6u, 0x04E6u, 1u);
        slide_start(object, 0x000A0000u, 0xFFFFD000u, 0x58u);
    } else if (state == 1u) {
        slide_to_58(object);
    }
}

/* @routine $00C89C
 * Kind $80: the same on a Japanese console, faster. */
void sor1_title_80(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        title_start(object, 0u, 0x1Cu, 6u, 0x04D9u, 2u);
        slide_start(object, 0x000AC000u, 0xFFFFE000u, 0x58u);
    } else if (state == 1u) {
        slide_to_58(object);
    }
}

/* @routine $00C8F2
 * Kind $88: stands still. */
void sor1_title_88(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) title_start(object, 0xACu, 0x48u, 6u, 0x04D9u, 3u);
}

/* @routine $00BB58
 * Kind $8E: stands still, at X $B4 or, with +$58, $DE. */
void sor1_title_8e(uint32_t object) {
    if (sor1_r8(object + 0x30u) != 0u) return;
    title_start(object, sor1_r8(object + 0x58u) == 0u ? 0xB4u : 0xDEu, 0x0Au, 8u, 0x822Fu, 0u);
}

/* @routine $00C924
 * Kind $78: blinks, 20 calls shown and 20 hidden (bit 0 of +1). */
void sor1_title_78(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        title_start(object, 0xA0u, 0xB0u, 4u, 0xC031u, 0u);
        sor1_w16(object + 0x54u, 0x14u);
        return;
    }
    if (!counted(object + 0x54u)) return;
    sor1_w16(object + 0x54u, 0x14u);
    sor1_w8(object + 1u, sor1_r8(object + 1u) ^ 1u);
}

/* @routine $00C97A
 * Kind $7A: rises 2 pixels a call to Y $C8; with +$58 it is there. */
void sor1_title_7a(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        title_start(object, 0xA0u, sor1_r8(object + 0x58u) == 0u ? 0xF0u : 0xC8u, 4u, 0xC031u, 1u);
        sor1_w16(object + 0x24u, 0xFFFEu);
    } else if ((int16_t)sor1_r16(object + 0x18u) > 0xC8) {
        sor1_move(object);
    } else {
        sor1_w16(object + 0x18u, 0xC8u);
    }
}

/* @routine $00C9D0
 * Kind $7B: goes right 4 pixels a call to X $80. */
void sor1_title_7b(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        title_start(object, sor1_r8(object + 0x58u) == 0u ? 0u : 0x80u, 0xD8u, 4u, 0xC031u, 2u);
        sor1_w16(object + 0x1Cu, 4u);
    } else if ((int16_t)sor1_r16(object + 0x10u) < 0x80) {
        sor1_move(object);
    } else {
        sor1_w16(object + 0x10u, 0x80u);
    }
}

/* @routine $00CA26
 * Kind $7C: goes left 4 pixels a call to X $C8. */
void sor1_title_7c(uint32_t object) {
    if (sor1_r8(object + 0x30u) == 0u) {
        title_start(object, sor1_r8(object + 0x58u) == 0u ? 0x140u : 0xC8u, 0xD8u, 4u, 0xC031u, 3u);
        sor1_w16(object + 0x1Cu, 0xFFFCu);
    } else if ((int16_t)sor1_r16(object + 0x10u) > 0xC8) {
        sor1_move(object);
    } else {
        sor1_w16(object + 0x10u, 0xC8u);
    }
}

/* @routine $00C618
 * Kind $70: draws the title's map, then brings its tiles ($FF1600 to $FF2C00) in at $FF0000,
 * every 17th byte each 6 calls, for 160 calls. $FFFA0E is 1 while it does. */
void sor1_title_tiles(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        flags_on(object, 1u);
        set_state(object, 1u);
        sor1_scroll_a_add(0xFF60u, 0x00DF0000u);
        break;
    case 1u:
        sor1_story_map(8u, 0xC39Au, 0x800000u);
        set_state(object, 2u);
        break;
    case 2u:
        for (uint32_t at = 0xFF0000u; at < 0xFF1600u; at += 0x80u) sor1_object_clear(at);
        sor1_w8(0xFFFA0Eu, 1u);
        sor1_w32(object + 0x50u, 0x00FF1600u);
        sor1_w16(object + 0x54u, 0xA0u);
        sor1_w16(object + 0x56u, 6u);
        set_state(object, 3u);
        break;
    case 3u: {
        if (counted(object + 0x54u)) {
            sor1_w8(0xFFFA0Eu, 0u);
            sor1_object_clear(object);
            return;
        }
        if (!counted(object + 0x56u)) return;
        sor1_w16(object + 0x56u, 6u);
        uint32_t from = sor1_r32(object + 0x50u);
        do {
            sor1_w8(from - 0x1600u, sor1_r8(from));
            from += 0x11u;
        } while (from <= 0x00FF2C00u);
        sor1_w32(object + 0x50u, from - 0x1600u);
        break;
    }
    default: break;
    }
}

/* @routine $00C36E
 * Kind $7E: makes the one that builds the title's texts, kind $77, or $81 on a Japanese
 * console, and ends. */
void sor1_title_texts(uint32_t object) {
    (void)make(1u, japanese() ? 0x81u : 0x77u);
    sor1_object_clear(object);
}

/* Colours 5 to 15 of line 0 come in while +$54 runs; then kind $7D is made and state `next` waits. */
static void title_colours(uint32_t object, uint8_t next) {
    if (!counted(object + 0x54u)) {
        sor1_story_level(object, 0u, 1, 0x001Fu);
        return;
    }
    (void)make(1u, 0x7Du);
    sor1_w16(object + 0x54u, 0x64u);
    set_state(object, next);
}

/* The two maps from `map` on, and palette $C to fade to with a step every `every` calls. */
static void title_maps(uint32_t object, uint32_t map, uint8_t every) {
    sor1_story_map(map, 0x044Du, 0x800000u);
    sor1_story_map(map + 1u, 0x044Du, 0x800000u);
    sor1_w8(object + 0x68u, every);
    sor1_story_fade(object, sor1_story_palette(12u));
}

/* @routine $00C394
 * Kind $77: brings in the title's texts one after the other, and ends. */
void sor1_title_77(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        flags_on(object, 1u);
        palette(11u);
        planes_level();
        (void)make(1u, 0x75u);
        sor1_w16(object + 0x54u, 0x14u);
        set_state(object, 1u);
        break;
    case 1u:
        if (!counted(object + 0x54u)) return;
        (void)make(1u, 0x76u);
        sor1_w16(object + 0x54u, 0x28u);
        set_state(object, 2u);
        break;
    case 2u:
        if (!counted(object + 0x54u)) return;
        title_maps(object, 9u, 2u);
        sor1_w16(object + 0x54u, 0x28u);
        set_state(object, 3u);
        break;
    case 3u: title_colours(object, 4u); break;
    case 4u:
        if (!counted(object + 0x54u)) return;
        (void)make(1u, 0x79u);
        (void)make(0u, 0x8Eu);
        sor1_object_clear(object);
        break;
    default: break;
    }
}

/* @routine $00C492
 * Kind $81: the same on a Japanese console. */
void sor1_title_81(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        flags_on(object, 1u);
        palette(11u);
        palette(14u);
        planes_level();
        (void)make(1u, 0x80u);
        sor1_w16(object + 0x54u, 0x28u);
        set_state(object, 1u);
        break;
    case 1u:
        if (!counted(object + 0x54u)) return;
        title_maps(object, 11u, 3u);
        (void)make(2u, 0x88u);
        sor1_w16(object + 0x54u, 0x32u);
        set_state(object, 2u);
        break;
    case 2u: title_colours(object, 3u); break;
    case 3u:
        if (!counted(object + 0x54u)) return;
        (void)make(1u, 0x79u);
        sor1_w8(make(0u, 0x8Eu) + 0x58u, 1u);
        sor1_object_clear(object);
        break;
    default: break;
    }
}
