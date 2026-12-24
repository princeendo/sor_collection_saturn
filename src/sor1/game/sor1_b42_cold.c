/* Batch 42, cold: the ending with the staff's names: its text, its pictures and their colours. */
#include "sor1_game.h"
SOR1_COLD_CODE

static void set_state(uint32_t object, uint8_t state) { sor1_w8(object + 0x30u, state); }
static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }

/* Count the word at `at` down; true at 0. */
static bool counted(uint32_t at) {
    const uint16_t left = (uint16_t)(sor1_r16(at) - 1u);
    sor1_w16(at, left);
    return left == 0u;
}

/* An object's life, +$66: at 0 the object ends. */
static bool life_over(uint32_t object) {
    if (!counted(object + 0x66u)) return false;
    sor1_object_clear(object);
    return true;
}

/* The object of kind `type` in group 1; if there is none, the address after the group, which is
 * written to as in the original. */
static uint32_t find(uint8_t type) {
    uint32_t object;
    (void)sor1_object_find(1u, type, &object);
    return object;
}

/* @routine $00BA82
 * One step of a text that is typed in the plane: the byte at `text` to VRAM `place`. Up to $7F it
 * is a cell number, `add` added; with `erase` the blank cell (+$5A) goes there instead. The others:
 * 0 is the blank cell; $FF a new line, `row` further than the last one's start (+$52); $FE the text's
 * end (+$58 = 1; nothing else changes); $FD +$58 = 2; $FC a new line and one more in +$58 (no text has a lower one). The next place and
 * text go to +$50 and +$5E. */
void sor1_type_step(uint32_t object, uint32_t text, uint16_t place, uint16_t add, uint16_t row, bool erase) {
    const int8_t code = (int8_t)sor1_data(text, 1u)[0];
    if (code >= 0) {
        sor1_cell_send(place, erase || code == 0 ? sor1_r16(object + 0x5Au) : (uint16_t)(code + add));
        place = (uint16_t)(place + 2u);
    } else if (code == -2) {
        sor1_w8(object + 0x58u, 1u);
        return;
    } else if (code == -3) {
        sor1_w8(object + 0x58u, 2u);
    } else {
        if (code == -4) sor1_w8(object + 0x58u, sor1_r8(object + 0x58u) + 1u);
        place = (uint16_t)(sor1_r16(object + 0x52u) + row);
        sor1_w16(object + 0x52u, place);
    }
    sor1_w16(object + 0x50u, place);
    sor1_w32(object + 0x5Eu, text + 1u);
}

/* @routine $00C318
 * The story's next map (sor1_story_map_next()), and an object that lights its colours up:
 * sor1_make_82(0), whose address (A1) callers go on from. */
uint32_t sor1_story_map_light(uint32_t object) {
    sor1_story_map_next(object);
    return sor1_make_82(0u);
}

/* @inside $00BE44
 * The next (+$59) four longwords of colours at $03F4FE, to $FFF446. */
static void colours_next(uint32_t object) {
    const uint8_t index = sor1_r8(object + 0x59u);
    sor1_w8(object + 0x59u, (uint8_t)(index + 1u));
    const uint8_t *from = sor1_data(0x03F4FEu + index * 16u, 16u);
    for (uint32_t i = 0; i < 16u; i += 4u) sor1_w32(0xFFF446u + i, sor1_be32(from + i));
}

/* @inside $00BE74
 * The next (+$58, 0 to 4) cell of the table at $00BEA6 to VRAM $E42A, and its time to +$54. */
static void cell_next(uint32_t object) {
    const uint8_t index = sor1_r8(object + 0x58u);
    sor1_w8(object + 0x58u, index < 4u ? (uint8_t)(index + 1u) : 0u);
    const uint8_t *entry = sor1_data(0x00BEA6u + index * 4u, 4u);
    sor1_w16(object + 0x54u, sor1_be16(entry + 2));
    sor1_cell_send(0xE42Au, (uint16_t)(sor1_be16(entry) + 0x4100u));
}

/* @routine $00BD10
 * Kind $8B: changes a picture's palettes and colours by the clock, then, when it is told to (+$5A), ends the
 * two objects of kinds $87 and $89 (their +$58), and then keeps five cells going round. */
void sor1_story_8b(uint32_t object) {
    static const struct {
        uint16_t time;
        bool palette, colours;
    } steps[5] = {{0xC8u, true, true}, {0xC8u, true, false}, {0x64u, false, true}, {0x230u, true, true}, {0u, true, false}};
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_on(object, 1u);
        sor1_w16(object + 0x54u, 0xC8u);
        set_state(object, 1u);
        colours_next(object);
    } else if (state <= 5u) {
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x54u, steps[state - 1u].time);
        set_state(object, (uint8_t)(state + 1u));
        if (steps[state - 1u].palette) sor1_story_palette_next(object);
        if (steps[state - 1u].colours) colours_next(object);
    } else if (state == 6u) {
        if (sor1_r8(object + 0x5Au) == 0u) return;
        sor1_w8(find(0x87u) + 0x58u, 1u);
        sor1_w8(find(0x89u) + 0x58u, 1u);
        sor1_w16(object + 0x54u, 0x14u);
        set_state(object, 7u);
        sor1_story_palette_next(object);
    } else if (state <= 9u) {
        if (!counted(object + 0x54u)) return;
        if (state == 7u) {
            sor1_story_palette_next(object);
            sor1_w8(object + 0x58u, 0u);
        }
        set_state(object, state == 7u ? 8u : 9u);
        cell_next(object);
    }
}

/* @routine $00BB94
 * Kind $8C: a still picture whose colour 13 of palette line 3 lights up. It ends with its life (+$66). */
void sor1_story_8c(uint32_t object) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_on(object, 0x0Au);
        sor1_w16(object + 0x18u, 0x90u);
        sor1_w16(object + 0x10u, 0xC8u);
        sor1_state_next(object, 0x03ED66u, 2u, 0xE1BDu);
        sor1_w8(object + 0x0Au, 1u);
        sor1_w8(object + 0x68u, 3u);
        sor1_w8(object + 0x69u, 3u);
        sor1_w16(0xFFF4FAu, 0x00ACu);
    } else if (state == 1u) {
        sor1_story_level(object, 3u, 1, 0xDFFFu);
    }
}

/* @routine $00BB18
 * Kind $8D: moves plane B's lines $80 to $118 left, a pixel a call, for 143 calls or its life. */
void sor1_story_8d(uint32_t object) {
    if (life_over(object)) return;
    if (sor1_r8(object + 0x30u) == 0u) {
        flags_on(object, 1u);
        sor1_w16(object + 0x54u, 0x90u);
        set_state(object, 1u);
    }
    if (counted(object + 0x54u)) {
        sor1_object_clear(object);
    } else {
        sor1_scroll_b_add(0xFFFFu, 0x00980080u);
    }
}

/* Set up one of the two small objects that go left, at (`x`, `y`) with `speed`. */
static void leftward_start(uint32_t object, uint16_t x, uint16_t y, uint32_t speed, uint8_t frame) {
    flags_on(object, 0x0Au);
    sor1_w16(object + 0x18u, y);
    sor1_w16(object + 0x10u, x);
    sor1_w32(object + 0x1Cu, speed);
    sor1_state_next(object, 0x03ED66u, 0u, 0x61BDu);
    sor1_w8(object + 0x0Au, frame);
}

/* @inside $00BC2E
 * It goes left to X $46 and comes again from $F0, up to 15 pixels lower than Y $40; +$58 ends it. */
static void leftward_step(uint32_t object) {
    if (sor1_r8(object + 0x58u) != 0u) {
        sor1_object_clear(object);
    } else if (sor1_r16(object + 0x10u) > 0x46u) {
        sor1_move(object);
    } else {
        sor1_w16(object + 0x10u, 0xF0u);
        sor1_w16(object + 0x18u, (uint16_t)(0x40u + (sor1_random() & 0x0Fu)));
    }
}

/* @routine $00BBEE
 * Kind $87. */
void sor1_story_87(uint32_t object) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        leftward_start(object, 0x8Cu, 0x4Cu, 0xFFFFE800u, 0u);
    } else if (state == 1u) {
        leftward_step(object);
    }
}

/* @routine $00BC5C
 * Kind $89: slower. */
void sor1_story_89(uint32_t object) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        leftward_start(object, 0x9Eu, 0x44u, 0xFFFFF900u, 1u);
    } else if (state == 1u) {
        leftward_step(object);
    }
}

/* @routine $00BCA2
 * Kind $8A: lets the text's object (kind $84) go on (+$37), sinks slowly to Y $78, tells
 * kind $8B (+$5A) and ends. */
void sor1_story_8a(uint32_t object) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_on(object, 0x0Au);
        sor1_w8(find(0x84u) + 0x37u, 1u);
        sor1_w16(object + 0x18u, 0x64u);
        sor1_w16(object + 0x10u, 0xBEu);
        sor1_w32(object + 0x24u, 0x400u);
        sor1_state_next(object, 0x03ED66u, 2u, 0x61BDu);
    } else if (state == 1u) {
        if (sor1_r16(object + 0x18u) <= 0x78u) {
            sor1_move(object);
            return;
        }
        sor1_w8(find(0x8Bu) + 0x5Au, 1u);
        sor1_object_clear(object);
    }
}

/* @inside $00BF2A
 * From nibble +$50 of the tiles at $FF0000 on, every $3Dth of $C40: copied to the tiles at $FF0620, or,
 * with `hide`, cleared there. The next call starts where this one went past the end. */
static void nibbles(uint32_t object, bool hide) {
    uint16_t at = sor1_r16(object + 0x50u);
    do {
        const uint8_t mask = (at & 1u) != 0u ? 0x0Fu : 0xF0u;
        const uint32_t from = 0xFF0000u + (uint32_t)(at >> 1), to = from + 0x620u;
        sor1_w8(to, hide ? sor1_r8(to) & (uint8_t)~mask : sor1_r8(to) | (sor1_r8(from) & mask));
        at = (uint16_t)(at + 0x3Du);
    } while ((int16_t)at < 0xC40);
    sor1_w16(object + 0x50u, (uint16_t)(at - 0xC40u));
}

static void nibbles_step(uint32_t object, bool hide) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        flags_on(object, 1u);
        sor1_w32(object + 0x50u, 0x00FF0620u);
        sor1_w16(object + 0x54u, 4u);
        set_state(object, 1u);
    } else if (state == 1u && counted(object + 0x54u)) {
        sor1_w16(object + 0x54u, 4u);
        nibbles(object, hide);
    }
}

/* @routine $00BEBA
 * Kind $85: every 4 calls of its life, brings in 1 of 61 of a picture's pixels. */
void sor1_story_85(uint32_t object) { nibbles_step(object, false); }

/* @routine $00BF00
 * Kind $86: takes them away. */
void sor1_story_86(uint32_t object) { nibbles_step(object, true); }

/* @inside $00C0BC
 * Begin text +$59 of the table at $03F7D0: where its first cell goes and how many lines it has (+$31), from
 * the table at $00C100. */
static void text_start(uint32_t object) {
    const uint32_t index = sor1_r8(object + 0x59u);
    sor1_w32(object + 0x5Eu, 0x03F7D0u + (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(0x03F7D0u + index * 2u, 2u)));
    const uint8_t *entry = sor1_data(0x00C100u + index * 4u, 4u);
    sor1_w16(object + 0x50u, sor1_be16(entry));
    sor1_w16(object + 0x52u, sor1_be16(entry));
    sor1_w8(object + 0x31u, entry[3]);
    sor1_w8(object + 0x58u, 0u);
    sor1_w16(object + 0x54u, 2u);
    sor1_w16(object + 0x5Au, 0u);
}

/* Every 2 calls, a step of the text, `add` added to its cells; true when its lines (+$31) are done. */
static bool text_step(uint32_t object, uint16_t add, bool erase) {
    if (!counted(object + 0x54u)) return false;
    sor1_w16(object + 0x54u, 2u);
    sor1_type_step(object, sor1_r32(object + 0x5Eu), sor1_r16(object + 0x50u), add, 0x80u, erase);
    return sor1_r8(object + 0x31u) <= sor1_r8(object + 0x58u);
}

/* @routine $00BF76
 * Kind $84: types four of the staff's texts, each erased the same way after a time; it types the
 * fifth when it is told to (+$37), and ends. */
void sor1_story_text(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        flags_on(object, 1u);
        sor1_w16(0xFFF418u, 0x0888u);
        sor1_w16(0xFFF402u, 0x0EEEu);
        sor1_w8(0xFFFA01u, 1u);
        set_state(object, 1u);
        text_start(object);
        break;
    case 1u:
        if (!text_step(object, 0x8000u, false)) return;
        sor1_w16(object + 0x54u, sor1_be16(sor1_data(0x00BFF2u + sor1_r8(object + 0x59u) * 2u, 2u)));
        set_state(object, 2u);
        break;
    case 2u:
        if (!counted(object + 0x54u)) return;
        set_state(object, 3u);
        text_start(object);
        break;
    case 3u: {
        if (!text_step(object, 0u, true)) return;
        const uint8_t next = (uint8_t)(sor1_r8(object + 0x59u) + 1u);
        sor1_w8(object + 0x59u, next);
        if ((int8_t)next > 3) {
            set_state(object, 5u);
            return;
        }
        sor1_w16(object + 0x54u, 0x12Cu);
        set_state(object, 4u);
        break;
    }
    case 4u:
        if (!counted(object + 0x54u)) return;
        set_state(object, 1u);
        text_start(object);
        break;
    case 5u:
        if (sor1_r8(object + 0x37u) == 0u) return;
        set_state(object, 6u);
        text_start(object);
        break;
    case 6u:
        if (text_step(object, 0x8000u, false)) sor1_object_clear(object);
        break;
    default: break;
    }
}

/* @routine $00C114
 * Kind $82, for its life: palette line +$58 up to the palette at +$5E, or, with +$59, down to
 * black, a level every 6 calls. */
void sor1_story_82(uint32_t object) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        const bool down = sor1_r8(object + 0x59u) != 0u;
        flags_on(object, 1u);
        sor1_w8(object + 0x68u, 6u);
        set_state(object, down ? 2u : 1u);
        if (down) {
            sor1_w8(object + 0x69u, 6u);
        } else {
            sor1_story_fade(object, sor1_r32(object + 0x5Eu));
        }
    } else if (state <= 2u) {
        sor1_story_level(object, sor1_r8(object + 0x58u), state == 1u ? 1 : -1, 0u);
    }
}

/* Give an object of sor1_make_82(0) its palette and its line. */
static void light(uint32_t made, uint32_t index, uint8_t line) {
    sor1_w32(made + 0x5Eu, sor1_story_palette(index));
    sor1_w8(made + 0x58u, line);
}

/* @routine $00C17C
 * Kind $83: by the clock, puts the story's maps in the plane, with the objects that light their
 * colours up and take them down again. */
void sor1_story_83(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state > 6u) return;
    if (state != 0u && !counted(object + 0x54u)) {
        if (state == 6u && sor1_r16(object + 0x54u) == 2u) {
            sor1_fill32(0xFFF400u, 0u);
            sor1_w8(0xFFFA01u, 1u);
        }
        return;
    }
    switch (state) {
    case 0u:
        flags_on(object, 1u);
        light(sor1_story_map_light(object), 0u, 1u);
        sor1_w16(object + 0x54u, 0x198u);
        break;
    case 1u:
        sor1_w8(sor1_make_82(1u) + 0x58u, 1u);
        sor1_w16(object + 0x54u, 0x2E8u);
        break;
    case 2u:
        light(sor1_story_map_light(object), 1u, 1u);
        light(sor1_make_82(0u), 2u, 2u);
        sor1_w16(object + 0x54u, 0x198u);
        break;
    case 3u:
        sor1_w8(sor1_make_82(1u) + 0x58u, 1u);
        sor1_w8(sor1_make_82(1u) + 0x58u, 2u);
        sor1_w16(object + 0x54u, 0x370u);
        break;
    case 4u:
        light(sor1_story_map_light(object), 3u, 1u);
        sor1_w16(object + 0x54u, 0x198u);
        break;
    case 5u:
        sor1_w8(sor1_make_82(1u) + 0x58u, 1u);
        sor1_w16(object + 0x54u, 0x30Cu);
        break;
    default:
        light(sor1_story_map_light(object), 4u, 1u);
        light(sor1_make_82(0u), 5u, 2u);
        light(sor1_make_82(0u), 6u, 3u);
        light(sor1_make_82(0u), 22u, 0u);
        for (uint32_t i = 0; i < 4u; i++) sor1_story_map_next(object);
        sor1_object_clear(object);
        return;
    }
    set_state(object, (uint8_t)(state + 1u));
}
