/* Batch 43, cold: the opening: the story's words as they rise, and the three players' pictures and
 * texts. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VERSION = 0xA10001 };
/* Scroll lines: the last one's number from the first, then the first (sor1_scroll_b_add()). */
enum { ALL_LINES = 0x00DF0000, LINES_48_E0 = 0x00980048, LINES_0_90 = 0x00900000 };

static void set_state(uint32_t object, uint8_t state) { sor1_w8(object + 0x30u, state); }
static void flags_on(uint32_t object, uint8_t bits) { sor1_w8(object + 1u, sor1_r8(object + 1u) | bits); }
static void add_word(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }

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

/* Make an object of kind `type` in group 1. */
static uint32_t make(uint8_t type) {
    const uint32_t object = find(0u);
    sor1_w8(object, type);
    return object;
}

/* @inside $00CBAA
 * Begin text +$59 of the table at $03F9F2, at its place in the table at $00CBE0. */
static void text_start(uint32_t object) {
    const uint32_t index = sor1_r8(object + 0x59u);
    const uint16_t place = sor1_be16(sor1_data(0x00CBE0u + index * 2u, 2u));
    sor1_w16(object + 0x50u, place);
    sor1_w16(object + 0x52u, place);
    sor1_w32(object + 0x5Eu, sor1_be32(sor1_data(0x03F9F2u + index * 4u, 4u)));
    sor1_w8(object + 0x58u, 0u);
    sor1_w16(object + 0x54u, 1u);
    sor1_w16(object + 0x5Au, 0x014Du);
}

/* @routine $00CA7C
 * Kind $6A: types the three players' texts, a letter a call, with sound $A1 every 4th. Where a text
 * says so the cursor (cell $14D or $4D) blinks for 59 calls; at its end it tells kind $69 (+$58)
 * and waits for its own +$58. */
void sor1_players_text(uint32_t object) {
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        flags_on(object, 1u);
        sor1_w16(object + 0x54u, 0x28u);
        set_state(object, 1u);
        break;
    case 1u:
        if (!counted(object + 0x54u)) return;
        set_state(object, 2u);
        text_start(object);
        break;
    case 2u: {
        add_word(object + 0x56u, 0xFFFFu);
        if ((sor1_r16(object + 0x56u) & 3u) == 3u) sor1_sound_queue(0xA1u);
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x54u, 1u);
        sor1_type_step(object, sor1_r32(object + 0x5Eu), sor1_r16(object + 0x50u), 0x31u, 0x100u, false);
        const uint8_t said = sor1_r8(object + 0x58u);
        if (said == 0u) return;
        if (said == 2u) {
            sor1_w16(object + 0x54u, 0x3Cu);
            sor1_w8(object + 0x5Au, 0u);
        } else {
            sor1_w8(find(0x69u) + 0x58u, 1u);
        }
        sor1_w8(object + 0x58u, 0u);
        set_state(object, said == 2u ? 4u : 3u);
        break;
    }
    case 3u: {
        if (sor1_r8(object + 0x58u) == 0u) return;
        set_state(object, 1u);
        const uint8_t next = (uint8_t)(sor1_r8(object + 0x59u) + 1u);
        sor1_w8(object + 0x59u, next);
        if (next < 3u) {
            sor1_w16(object + 0x54u, 0x28u);
        } else {
            sor1_object_clear(object);
        }
        break;
    }
    case 4u:
        if (counted(object + 0x54u)) {
            sor1_cell_send(sor1_r16(object + 0x50u), 0x014Du);
            sor1_w16(object + 0x54u, 1u);
            set_state(object, 2u);
            sor1_w16(object + 0x5Au, 0x014Du);
        } else if ((sor1_r16(object + 0x54u) & 0x0Fu) == 8u) {
            const uint8_t shown = (uint8_t)(sor1_r8(object + 0x5Au) + 0x80u);
            sor1_w8(object + 0x5Au, shown);
            sor1_cell_send(sor1_r16(object + 0x50u), shown == 0u ? 0x014Du : 0x004Du);
        }
        break;
    default: break;
    }
}

/* The next pair of rows of the plane at $C000, column 9. */
static void next_rows(uint32_t at) {
    const uint16_t place = (uint16_t)(sor1_r16(at) + 0x100u);
    sor1_w16(at, place < 0xE012u ? place : 0xC012u);
}

/* @routine $00CBE6
 * Kind $64: the opening words' lines. Every 64 calls of its life, the next of 28 (another text on
 * a Japanese console) to VRAM +$50 and the empty line $03FB0E to +$52, two lines further; then
 * empty lines alone. */
void sor1_words_lines(uint32_t object) {
    if (life_over(object)) return;
    switch (sor1_r8(object + 0x30u)) {
    case 0u:
        flags_on(object, 1u);
        sor1_w16(object + 0x50u, 0xD212u);
        sor1_w16(object + 0x52u, 0xD312u);
        sor1_w16(object + 0x54u, 1u);
        set_state(object, 1u);
        break;
    case 1u: {
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x54u, 0x40u);
        const uint8_t line = sor1_r8(object + 0x58u);
        if (line >= 28u) {
            set_state(object, 2u);
            return;
        }
        const uint32_t lines = (sor1_dev_read(VERSION, 1u) & 0x80u) != 0u ? 0x03FB24u : 0x03FD8Cu;
        sor1_byte_map(lines + line * 22u, sor1_r16(object + 0x50u), 21u, 0u);
        sor1_byte_map(0x03FB0Eu, sor1_r16(object + 0x52u), 21u, 0u);
        sor1_w8(object + 0x58u, (uint8_t)(line + 1u));
        next_rows(object + 0x50u);
        next_rows(object + 0x52u);
        break;
    }
    case 2u: {
        if (!counted(object + 0x54u)) return;
        sor1_w16(object + 0x54u, 0x40u);
        const uint16_t place = sor1_r16(object + 0x52u);
        sor1_byte_map(0x03FB0Eu, place, 21u, 0u);
        sor1_w16(object + 0x50u, place >> 14); /* what is left of the VDP command; not read again */
        next_rows(object + 0x52u);
        break;
    }
    default: break;
    }
}

/* Every 4 calls of an object's life, after setting it up; true when it is time. */
static bool every_4(uint32_t object) {
    if (life_over(object)) return false;
    if (sor1_r8(object + 0x30u) == 0u) {
        flags_on(object, 1u);
        sor1_w16(object + 0x54u, 4u);
        set_state(object, 1u);
    }
    if (!counted(object + 0x54u)) return false;
    sor1_w16(object + 0x54u, 4u);
    return true;
}

/* @routine $00CCE8
 * Kind $65: plane A a pixel up every 4 calls of its life. */
void sor1_words_rise(uint32_t object) {
    if (every_4(object)) add_word(0xFFE00Eu, 1u);
}

/* @routine $00CD22
 * Kind $60: plane B a pixel left every 4 calls of its life. */
void sor1_words_left(uint32_t object) {
    if (every_4(object)) sor1_scroll_b_add(0xFFFFu, ALL_LINES);
}

/* @inside $00CFAA
 * The colour $ACE at `colour`; sor1_colour_446() takes it back. */
static void colour_ace(uint32_t colour) {
    sor1_w16(colour, 0x0ACEu);
    sor1_w8(0xFFFA01u, 1u);
}

/* States 3 and 6 of kind $69 end with a new object, whose address goes to +$50, and 40 calls of
 * state 9 before state `next`. */
static void next_part(uint32_t object, uint8_t type, uint8_t next) {
    sor1_w16(object + 0x50u, (uint16_t)make(type));
    sor1_w16(object + 0x54u, 0x15u);
    sor1_w8(object + 0x59u, next);
    sor1_w16(object + 0x56u, 0x28u);
    set_state(object, 9u);
}

/* States 1, 4 and 7 end with a part in its place: sound $A5, its name's colour, and the text goes on. */
static void part_there(uint32_t object, uint8_t next, uint32_t colour) {
    sor1_sound_queue(0xA5u);
    if (next == 2u) {
        sor1_w8(object + 0x58u, 0u);
        (void)make(0x6Au);
    } else {
        sor1_w8(find(0x6Au) + 0x58u, 1u);
    }
    set_state(object, next);
    colour_ace(colour);
}

/* States 2 and 5: when the text ends (+$58), sound $A1, and the part moves away for 9 calls. */
static void text_over(uint32_t object, uint8_t next, uint32_t colour) {
    if (sor1_r8(object + 0x58u) == 0u) return;
    sor1_sound_queue(0xA1u);
    sor1_w8(object + 0x58u, 0u);
    sor1_w16(object + 0x54u, 0x0Au);
    set_state(object, next);
    sor1_colour_446(colour);
}

/* @routine $00CD66
 * Kind $69: leads the three players' pictures: each of kinds $67, $68 and $66 slides in with a plane, waits
 * for its text (kind $6A), and the first two move away up or down. */
void sor1_players_show(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    const uint32_t part = 0xFF0000u + sor1_r16(object + 0x50u);
    switch (state) {
    case 0u:
        flags_on(object, 1u);
        sor1_w16(object + 0x50u, (uint16_t)make(0x67u));
        sor1_w16(object + 0x54u, 0x15u);
        set_state(object, 1u);
        sor1_w16(0xFFE00Eu, 0xFFB8u);
        sor1_w16(0xFFE10Eu, 0xFFC0u);
        sor1_scroll_a_add(0x140u, ALL_LINES);
        sor1_palette_load(sor1_story_palette(8u));
        break;
    case 1u:
        if (counted(object + 0x54u)) {
            part_there(object, 2u, 0xFFF416u);
        } else {
            sor1_scroll_b_add(0xFFF0u, LINES_0_90);
        }
        break;
    case 2u: text_over(object, 3u, 0xFFF416u); break;
    case 3u:
        if (counted(object + 0x54u)) {
            next_part(object, 0x68u, 4u);
            sor1_scroll_b_add(0x140u, LINES_48_E0);
            sor1_scroll_a_add(0xFEC0u, ALL_LINES);
        } else {
            add_word(0xFFE10Eu, 8u);
            add_word(part + 0x18u, 0xFFF8u);
        }
        break;
    case 4u:
        if (counted(object + 0x54u)) {
            part_there(object, 5u, 0xFFF41Au);
        } else {
            sor1_scroll_a_add(0xFFF0u, ALL_LINES);
        }
        break;
    case 5u: text_over(object, 6u, 0xFFF41Au); break;
    case 6u:
        if (counted(object + 0x54u)) {
            next_part(object, 0x66u, 7u);
            sor1_scroll_b_add(0xFEC0u, LINES_48_E0);
        } else {
            add_word(0xFFE00Eu, 0xFFF8u);
            add_word(part + 0x18u, 8u);
        }
        break;
    case 7u:
        if (counted(object + 0x54u)) {
            part_there(object, 8u, 0xFFF418u);
        } else {
            sor1_scroll_b_add(0xFFF0u, LINES_48_E0);
        }
        break;
    case 8u:
        if (sor1_r8(object + 0x58u) == 0u) return;
        sor1_w8(find(0x6Au) + 0x58u, 1u);
        sor1_colour_446(0xFFF418u);
        sor1_object_clear(object);
        break;
    case 9u:
        if (counted(object + 0x56u)) set_state(object, sor1_r8(object + 0x59u));
        break;
    default: break;
    }
}

/* @routine $00CFB8
 * Kind $6B: with sound $B5, moves the three pictures (kinds $66 to $68) and the planes' parts apart, 8 pixels
 * a call for 39 calls; then puts the pictures in state 2, clears the palettes and ends. */
void sor1_players_apart(uint32_t object) {
    if (life_over(object)) return;
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state == 0u) {
        sor1_sound_queue(0xB5u);
        flags_on(object, 1u);
        sor1_w16(object + 0x54u, 0x28u);
        set_state(object, 1u);
        sor1_w16(object + 0x50u, (uint16_t)find(0x66u));
        sor1_w16(object + 0x52u, (uint16_t)find(0x67u));
        sor1_w16(object + 0x56u, (uint16_t)find(0x68u));
        return;
    }
    if (state != 1u) return;
    const uint32_t right = 0xFF0000u + sor1_r16(object + 0x50u);
    const uint32_t left = 0xFF0000u + sor1_r16(object + 0x52u), left_too = 0xFF0000u + sor1_r16(object + 0x56u);
    if (!counted(object + 0x54u)) {
        add_word(left + 0x10u, 0xFFF8u);
        add_word(right + 0x10u, 8u);
        add_word(left_too + 0x10u, 0xFFF8u);
        sor1_scroll_b_add(0xFFF8u, 0x00480000u);
        sor1_scroll_b_add(8u, 0x00DF0048u);
        sor1_scroll_a_add(0xFFF8u, ALL_LINES);
        return;
    }
    set_state(left, 2u);
    set_state(right, 2u);
    set_state(left_too, 2u);
    sor1_w8(0xFFFA01u, 1u);
    sor1_object_clear(0xFFF400u); /* $00805A: the shown palette and the full one */
    sor1_object_clear(0xFFF480u);
    sor1_object_clear(object);
}
