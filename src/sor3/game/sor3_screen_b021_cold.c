/* Screens between the levels, and the texts of scenes. */
#include "sor3_b021.h"

SOR3_COLD_CODE

enum { COUNT_A = 0xFF8804, STEP_A = 0xFF8805, LEVEL = 0xFFFB04, PART = 0xFFFB02 };

/* A word offset into a table, as the 68000 adds it. */
static uint32_t offset(uint32_t n) { return (uint32_t)(int32_t)(int16_t)(uint16_t)n; }

/* @routine $043D7A
 * An object of kind $118 that can be hit, 64 over the ground at y $E0; the caller gives its x. */
void sor3_scenery_043D7A(uint32_t object) {
    sor3_scenery_new(object, 0x118u, 0x0564u, 0x1Cu);
    sor3_w16(object + 0x44u, 0xE0u);
    sor3_w16(object + 0x3Cu, 0xFFC0u);
    sor3_bits_on(object + 0x58u, 0x80u);
    sor3_w16(object + 0x30u, 8u);
    sor3_w8(object + 0x1Fu, 0u);
    sor3_w16(object + 0x7Cu, 0u);
}

/* For each level 8 parts of 8 bytes; the last word is 0 where there is no such part. */
SOR3_ADDR(k_levels_044422, 0x0440C6, 0x04526E, 0x0440C6);

/* @routine $044422
 * Is there this part of this level? */
bool sor3_level_listed_044422(void) {
    const uint32_t entry = offset(((uint32_t)sor3_r16(LEVEL) << 6) + ((uint32_t)sor3_r16(PART) << 3));
    return sor3_be16(sor3_data(SOR3_ED(k_levels_044422) + entry + 6u, 2u)) != 0u;
}

SOR3_ADDR(k_colour_0444AE, 0x0444FC, 0x04569E, 0x0444FC);

/* @routine $0444AE
 * One colour goes through 14, every 2 frames. */
void sor3_screen_colour_0444AE(void) {
    if (!sor3_due(COUNT_A, 2u)) return;
    sor3_colours_send();
    sor3_colour(33u, sor3_data(SOR3_ED(k_colour_0444AE) + 2u * sor3_step_on(STEP_A, 14u), 2u));
}

/* @routine $045F54
 * An object of kind $10A; the caller gives its place and animation. */
void sor3_screen_object_045F54(uint32_t object) {
    sor3_scenery(object, 0x6185u, 0x1Eu);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Cu, 0x10Au);
}

SOR3_ADDR(k_glint, 0x045FFA, 0x0470DE, 0x045FFA);

/* @routine $045F9E
 * A glint of six colours goes one colour on every 4 frames and runs out at the end of its 16,
 * where it stays. */
void sor3_screen_glint_045F9E(void) {
    const bool first = sor3_due(COUNT_A, 4u), end = sor3_r8(STEP_A) == 15u;
    if (!first && !end) return;
    if (!end) sor3_w8(STEP_A, (uint8_t)(sor3_r8(STEP_A) + 1u));
    sor3_colours_send();
    const uint8_t *const glint = sor3_data(SOR3_ED(k_glint), 12u);
    uint32_t to = 0xFFFA40u + 2u * sor3_r8(STEP_A);
    for (uint32_t i = 0u; i < 12u; i += 2u) {
        sor3_w16(to, sor3_be16(glint + i));
        to += 2u;
        if (to == 0xFFFA60u) return;
    }
}

/* @routine $04623A
 * An object of kind $11C at a fixed place. */
void sor3_screen_object_04623A(uint32_t object) {
    sor3_scenery_new(object, 0x11Cu, 0x617Au, 0x1Cu);
    sor3_bits_off(object + 0x1Eu, 2u);
    sor3_place(object, 0x74u, 0x100u);
}

/* @routine $046488
 * An object of kind $11E from a list: animation, place and two speeds. */
uint32_t sor3_screen_object_046488(uint32_t object, uint32_t list) {
    const uint8_t *const entry = sor3_data(list, 14u);
    sor3_scenery(object, 0x61F7u, 0x1Cu);
    sor3_w16(object, 2u);
    sor3_w16(object + 0x0Eu, sor3_be16(entry));
    sor3_place(object, sor3_be16(entry + 2), sor3_be16(entry + 4));
    sor3_w32(object + 0x70u, sor3_be32(entry + 6));
    sor3_w32(object + 0x74u, sor3_be32(entry + 10));
    sor3_w16(object + 0x3Cu, 0x40u);
    sor3_w16(object + 0x0Cu, 0x11Eu);
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0x4Cu, 1u << 16);
    sor3_w16(object + 0x7Cu, 0u);
    return list + 14u;
}

/* A part of a colour, `part` 64ths of the way to `end`; in words, as the original counts. */
static uint32_t mixed(uint32_t from, uint32_t end, uint32_t part) {
    return ((from * (0x40u - part) + end * part) & 0xFFFFu) >> 6;
}

/* @routine $0468B0
 * 32 colours are made from those 64 further on, `part` 64ths of the way to blue 6, green 8, red 8. */
void sor3_colours_fade_0468B0(uint16_t part) {
    for (uint32_t at = 0xFFFA20; at < 0xFFFA60; at += 2u) {
        const uint32_t colour = sor3_r16(at + 0x80u);
        const uint32_t blue = mixed(colour >> 8, 6u, part), green = mixed((colour & 0xE0u) >> 4, 8u, part);
        const uint32_t red = mixed(colour & 0x0Eu, 8u, part);
        sor3_w16(at, (uint16_t)(blue << 8 | green << 4 | red));
    }
    sor3_colours_send();
}

/* The player's number for each place of the choice. */
SOR3_ADDR(k_players_048442, 0x04846A, 0x048E22, 0x04846A);

/* @routine $048442
 * The players that were chosen; a second one only if there is one. */
void sor3_players_chosen_048442(void) {
    const uint32_t table = SOR3_ED(k_players_048442);
    sor3_w16(0xFFFF18, sor3_be16(sor3_data(table + offset(2u * sor3_r16(0xFF8850)), 2u)));
    if ((sor3_r16(0xFFFF1A) & 0x8000u) != 0u) return;
    sor3_w16(0xFFFF1A, sor3_be16(sor3_data(table + offset(2u * sor3_r16(0xFF8854)), 2u)));
}

/* Level and part for each place of the choice. */
SOR3_ADDR(k_places_048576, 0x048590, 0x048F48, 0x048590);

/* @routine $048576
 * The place that was chosen to fight in. */
void sor3_level_chosen_048576(void) {
    const uint8_t *const place = sor3_data(SOR3_ED(k_places_048576) + offset(4u * sor3_r16(0xFF8858)), 4u);
    sor3_w16(LEVEL, sor3_be16(place));
    sor3_w16(PART, sor3_be16(place + 2));
}

/* @routine $0485B8
 * An object of kind $11A at y $10; the caller gives its state, x and animation. */
void sor3_screen_object_0485B8(uint32_t object) {
    sor3_scenery(object, 0x0132u, 0x1Cu);
    sor3_w16(object + 0x44u, 0x10u);
    sor3_w16(object + 0x0Cu, 0x11Au);
}

/* @routine $048670
 * A player in the choice, at y $CC of the screen; the caller gives the rest. */
void sor3_screen_object_048670(uint32_t object) {
    sor3_w16(object, 2u);
    sor3_w16(object + 0x44u, 0xCCu);
    sor3_w16(object + 0x38u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_bits_on(object + 0x1Eu, 0x98u);
    sor3_bits_off(object + 0x1Eu, 4u);
    sor3_bits_on(object + 0x5Au, 0x80u);
}

/* Seven bytes from an odd place, 4 further for each step: a byte and three words. */
SOR3_ADDR(k_foes_04872C, 0x04875D, 0x04910D, 0x04875D);

/* @routine $04872C
 * The values that the last level's enemy starts with, by the word at $FFFF08. */
void sor3_foe_chosen_04872C(void) {
    const uint8_t *const from = sor3_data(SOR3_ED(k_foes_04872C) + offset(4u * sor3_r16(0xFFFF08)), 7u);
    sor3_w8(0xFF88E2, from[0]);
    sor3_w16(0xFF88E4, sor3_be16(from + 1));
    sor3_w16(0xFF88E6, sor3_be16(from + 3));
    sor3_w16(0xFF88EA, sor3_be16(from + 5));
    sor3_w16(0xFF88F4, sor3_be16(from + 5));
}

enum { LIST_SIGN = 0xFF882E };

/* @routine $049324
 * The list gives sign 1 and goes on. */
bool sor3_list_wait_049324(void) {
    sor3_w8(LIST_SIGN, 1u);
    return false;
}

/* @routine $049328
 * The list gives sign 2 and goes on. */
bool sor3_list_wait_049328(void) {
    sor3_w8(LIST_SIGN, 2u);
    return false;
}

/* @routine $04932C
 * The list gives sign 3 and goes on. */
bool sor3_list_wait_04932C(void) {
    sor3_w8(LIST_SIGN, 3u);
    return false;
}

/* @routine $049330
 * Wait until the sign is taken. */
bool sor3_list_wait_049330(void) { return sor3_r8(LIST_SIGN) != 0u; }

/* @routine $049A52
 * To mode $28. The cartridge has this address as an exception's vector, and no code leads here. */
void sor3_title_next_049A52(void) { sor3_w16(0xFFFB00, 0x28u); }

/* @routine $049F22
 * @routine JP $04AB68
 * Colours from the cartridge; $049F22 takes 64 bytes, and Japan's $04AB68 the last 32 of them. */
void sor3_colours_copy_049F22(uint32_t to, uint32_t from, uint32_t size) {
    const uint8_t *const colours = sor3_data(from, size);
    for (uint32_t i = 0u; i < size; i += 2u) sor3_w16(to + i, sor3_be16(colours + i));
}

enum { TEXT_TIME = 0xFFA910, TEXT_SECOND = 0xFFA914, TEXT_TICK = 0xFFA916, TEXT_DUE = 0xFFA917, TEXT_ENTRY = 0xFFA918 };

/* @routine $049FA4
 * The scene's text goes on with the entry after this one. */
void sor3_text_next_049FA4(uint32_t entry) { sor3_w32(TEXT_ENTRY, entry + 8u); }

/* @routine JP $04AC3C
 * One line of cells of Japan's text, which lie in fours: cells 0 and 1 of each, `count` + 1 times. */
void sor3_text_cells_jp04AC3C(uint32_t control, uint16_t cell, uint16_t count) {
    sor3_dev_write(SOR3_VDP_CTRL, control, 4u);
    for (uint32_t i = 0u; i <= count; i++, cell = (uint16_t)(cell + 4u)) {
        sor3_dev_write(SOR3_VDP_DATA, cell, 2u);
        sor3_dev_write(SOR3_VDP_DATA, (uint16_t)(cell + 1u), 2u);
    }
}

/* The VDP's control long for the line below. */
static uint32_t line_below(uint32_t control) { return (control + (0x80u << 16)) & 0x5FFF0003u; }

/* @routine $04A000
 * A line of the USA's text, `count` + 1 letters of two cells, one over the other. */
uint32_t sor3_text_line_04A000(uint32_t text, uint32_t control, uint16_t cell, uint16_t count) {
    for (uint32_t i = 0u; i <= count; i++) {
        const uint32_t letter = 2u * sor3_data(text++, 1u)[0] + cell;
        sor3_dev_write(SOR3_VDP_CTRL, control, 4u);
        sor3_dev_write(SOR3_VDP_DATA, (uint16_t)letter, 2u);
        sor3_dev_write(SOR3_VDP_CTRL, line_below(control), 4u);
        sor3_dev_write(SOR3_VDP_DATA, (uint16_t)(letter + 1u), 2u);
        control += 2u << 16;
    }
    return text;
}

/* @routine $04A06C
 * The text's time goes on by `speed`. At each 8 of its high word it ticks; at the tick for which
 * the next entry waits, that is due, or the text is at its end (2). */
void sor3_text_clock_04A06C(uint32_t speed) {
    const uint32_t time = sor3_r32(TEXT_TIME), now = time + speed;
    sor3_w32(TEXT_TIME, now);
    if ((((now ^ time) >> 16) & 8u) == 0u) return;
    const uint16_t second = (uint16_t)(sor3_r16(TEXT_SECOND) + 1u);
    sor3_w16(TEXT_SECOND, second);
    sor3_w8(TEXT_TICK, 0xFFu);
    const uint8_t *const entry = sor3_data(sor3_r32(TEXT_ENTRY), 4u);
    if (sor3_be16(entry + 2) != second) return;
    if (entry[0] == 2u) sor3_w32(TEXT_ENTRY, 0u);
    else sor3_w8(TEXT_DUE, 0xFFu);
}

/* @routine JP $04ACAC
 * One letter of Japan's text, two cells wide and two high. */
uint16_t sor3_text_letter_jp04ACAC(uint32_t control, uint16_t cell) {
    for (uint32_t row = 0u; row < 2u; row++, control += 0x80u << 16) {
        sor3_dev_write(SOR3_VDP_CTRL, control, 4u);
        sor3_dev_write(SOR3_VDP_DATA, cell++, 2u);
        sor3_dev_write(SOR3_VDP_DATA, cell++, 2u);
    }
    return cell;
}

/* @routine $04A0D4
 * The VDP's control long for the text's place: 3 lines for each row at $FFA902, 2 cells for each
 * column at $FFA900. */
uint32_t sor3_text_place_04A0D4(uint16_t start) {
    const uint32_t at = (0x180u * sor3_r16(0xFFA902) + 4u * sor3_r16(0xFFA900) + start + 0xC40Au) & 0xFFFFu;
    return ((at & 0x3FFFu) | 0x4000u) << 16 | at >> 14;
}

/* @routine JP $04AD2A
 * Did a player press start to leave the scene? */
bool sor3_scene_skip_jp04AD2A(void) { return ((sor3_r8(0xFFF705) | sor3_r8(0xFFF709)) & 0x80u) != 0u; }

/* The USA's letters: a word with their number - 1, then a longword each, a bit for each pixel. */
SOR3_ADDR_ALL(k_letters, 0x27D2A0);

/* @routine $04A126
 * The letters' pixels to the VDP, in colour 1 on 0. */
void sor3_letters_load_04A126(uint32_t control) {
    sor3_dev_write(SOR3_VDP_CTRL, control, 4u);
    const uint32_t last = sor3_be16(sor3_data(k_letters, 2u));
    for (uint32_t i = 0u; i <= last; i++) {
        uint32_t bits = sor3_be32(sor3_data(k_letters + 2u + 4u * i, 4u));
        for (uint32_t row = 0u; row < 8u; row++, bits <<= 4) {
            sor3_dev_write(SOR3_VDP_DATA, (bits >> 31 & 1u) << 12 | (bits >> 30 & 1u) << 8 | (bits >> 29 & 1u) << 4 | (bits >> 28 & 1u), 2u);
        }
    }
}

/* @routine $04A16E
 * Did player 1 press start to leave the scene? */
bool sor3_scene_skip_04A16E(void) { return (sor3_r8(0xFFF705) & 0x80u) != 0u; }

/* @routine $04A58C
 * The count runs down; at 0 the scene's next step follows. */
void sor3_scene_count_04A58C(void) {
    const uint16_t left = (uint16_t)(sor3_r16(0xFFF50C) - 1u);
    sor3_w16(0xFFF50C, left);
    if (left == 0u) sor3_w16(0xFFF504, (uint16_t)(sor3_r16(0xFFF504) + 1u));
}

/* @routine $04A7F2
 * A block of cells from work RAM to the VDP, `columns` + 1 by `rows` + 1; a row there has 128 cells. */
void sor3_cells_block_04A7F2(uint32_t control, uint32_t from, uint16_t columns, uint16_t rows) {
    for (uint32_t row = 0u; row <= rows; row++, control += 0x100u << 16) {
        sor3_dev_write(SOR3_VDP_CTRL, control, 4u);
        for (uint32_t i = 0u; i <= columns; i++, from += 2u) sor3_dev_write(SOR3_VDP_DATA, sor3_r16(from), 2u);
    }
}

/* One digit of the options at a fixed place. */
static void digit(uint32_t control, uint32_t cell) {
    sor3_dev_write(SOR3_VDP_CTRL, control, 4u);
    sor3_dev_write(SOR3_VDP_DATA, cell & 0xFFFFu, 2u);
}

/* @routine $04AD08
 * The option at $FFFF0A, from 0. */
void sor3_option_number_04AD08(uint16_t look) { digit(0x45300003u, sor3_r16(0xFFFF0A) + 0x86C0u + look); }

/* Where the editions keep the option. */
SOR3_VALUE(uint32_t, k_option_04B182, 0xFFFF30, 0xFFFF2C, 0xFFFF30);

/* @routine $04B182
 * Another option, from 1. */
void sor3_option_number_04B182(uint16_t look) { digit(0x4A320003u, sor3_r16(SOR3_ED(k_option_04B182)) + 0x86C1u + look); }
