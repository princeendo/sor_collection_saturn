/* A picture made of a shape and the stage behind it, and states of two kinds of enemy.
 * +$00 is an object's state, +$0E its frame (bit 0: looks right), +$D0 a time. */
#include "sor3_b010.h"

enum { TILES = 0xFF2800 };

/* One column: `lines` longwords from the two tiles that lie under it. */
static void fill_lines(sor3_fill_t *fill, uint32_t left, uint32_t right, int16_t last, uint32_t turn) {
    for (uint32_t n = 0u; n <= (uint32_t)last; n++) {
        uint32_t dots = sor3_r32(fill->shape);
        if (dots != 0u) {
            const uint32_t both = (sor3_r32(left + 4u * n) & fill->left) | (sor3_r32(right + 4u * n) & fill->right);
            dots &= turn == 0u ? both : both << turn | both >> (32u - turn);
        }
        sor3_w32(fill->to, dots);
        fill->shape += 4u;
        fill->to += 4u;
    }
}

static uint32_t tile(uint16_t offset) { return TILES + (uint32_t)(int32_t)(int16_t)offset; }

/* @routine $0173A0
 * @routine $01741C
 * @routine $01749C
 * @routine $01751C
 * Each column takes lines from two rows of the map: from the line $F812 on $F814 + 1 of the
 * upper one, then $F816 + 1 of the lower one, none where it is negative. */
void sor3_shape_fill(sor3_fill_t *fill, uint16_t last_column, uint32_t turn) {
    const uint16_t first = sor3_r16(0xFFF812);
    const int16_t upper = (int16_t)sor3_r16(0xFFF814), lower = (int16_t)sor3_r16(0xFFF816);
    turn &= 31u;
    for (uint32_t n = 0u; n <= last_column; n++) {
        const uint32_t cell = fill->map + (uint32_t)(int32_t)(int16_t)sor3_be16(sor3_data(fill->list, 2u));
        fill->list += 2u;
        if (upper >= 0) {
            fill_lines(fill, tile((uint16_t)(sor3_r16(cell) + first)), tile((uint16_t)(sor3_r16(cell + 2u) + first)), upper, turn);
        }
        if (lower >= 0) fill_lines(fill, tile(sor3_r16(cell + 0xC0u)), tile(sor3_r16(cell + 0xC2u)), lower, turn);
    }
}

/* @routine $017DD8
 * @routine $017DF0
 * The record of $20 bytes that belongs to one of the slots from $FFE100 on. */
uint32_t sor3_part_record(uint32_t part) { return 0xFFFFA900u + ((uint16_t)(part - 0xE100u) >> 2); }

/* For each frame: 0, 1, or 2 for one that keeps what it has. */
SOR3_ADDR(k_frame_palettes, 0x017E4C, 0x018C9E, 0x017E4C);

/* @routine $017E00 */
void sor3_frame_palette(uint32_t object) {
    if (sor3_r16(object + 0x0Cu) == 0x9Eu || sor3_r16(object) == 0x76u) return;
    const uint16_t frame = sor3_r16(object + 0x0Eu) & 0xFFFEu;
    const uint16_t which = sor3_be16(sor3_data(SOR3_ED(k_frame_palettes) + (uint32_t)(int32_t)(int16_t)frame, 2u));
    if (which == 2u) return;
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    sor3_w8(object + 0x1Eu, which == 0u ? flags & 0x7Fu : flags | 0x80u);
    sor3_w16(object + 0x0Au, (sor3_r16(object + 0x0Au) & 0xE000u) | (which == 0u ? 0x187u : 0x47Au));
}

/* @routine $017EBC
 * How many of the five slots from $FFE700 on are empty before the first that is in use. */
uint16_t sor3_parts_empty(void) {
    uint16_t n = 0u;
    while (n < 5u && sor3_r16(0xFFE700u + 0x80u * n) == 0u) n++;
    return n;
}

static void state(uint32_t object, uint16_t now, uint16_t frame) {
    sor3_w16(object, now);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | frame);
}

static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }
static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) & (uint8_t)~bits); }

/* The place in a table of `size` bytes a level; the sixth level (+$DF) is the last. */
static const uint8_t *level_data(uint32_t object, uint32_t table, uint32_t size) {
    const uint32_t level = sor3_r8(object + 0xDFu);
    return sor3_data(table + size * (level > 5u ? 5u : level), size);
}

static void copy(uint32_t to, const uint8_t *from, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) sor3_w8(to + i, from[i]);
}

SOR3_ADDR(k_first_boxes, 0x018038, 0x018E8A, 0x018038);
SOR3_ADDR(k_first_speeds, 0x0180F8, 0x018F4A, 0x0180F8);

/* @routine $017F68
 * The first state of a kind: its values by level, and its life in six parts. */
void sor3_foe_17f68(uint32_t object) {
    for (uint32_t i = 0xACu; i <= 0xCCu; i += 2u) sor3_w16(object + i, 0u);
    sor3_w8(object + 0xDEu, (sor3_r8(object + 0xDEu) | 0x14u) & 0xFEu);
    copy(object + 0xE0u, level_data(object, SOR3_ED(k_first_boxes), 0x20u), 0x20u);
    copy(object + 0xC6u, level_data(object, SOR3_ED(k_first_speeds), 8u), 8u);
    sor3_w16(object + 0xBEu, sor3_r16(object + 0xC6u));
    sor3_w16(object + 0xC0u, sor3_r16(object + 0xCAu));
    set_bits(object + 0x1Eu, 0x80u);
    set_bits(object + 0x58u, 0x80u);
    sor3_w16(object + 0x30u, 4u);
    sor3_w32(0xFFF720, 0x4FC00082u);
    sor3_w16(object + 0xCEu, 0u);
    uint16_t life = (uint16_t)(0x34u * sor3_r16(object + 0x8Au) + sor3_r8(object + 0x6Cu));
    const uint16_t part = life / 6u;
    for (uint32_t i = 0xB0u; i <= 0xB8u; i += 2u) {
        life = (uint16_t)(life - part);
        sor3_w16(object + i, life);
    }
    sor3_w8(object + 0xBCu, 0u);
    sor3_w16(object + 0xAEu, 0u);
    state(object, 0x30u, 0x38u);
}

/* @routine $018128
 * Once the picture has come to $1C0. */
void sor3_foe_18128(uint32_t object) {
    if (sor3_r16(0xFFF710) != 0x1C0u) return;
    sor3_w16(0xFFF674, 0x310u);
    (void)sor3_sound_request(1u);
    sor3_w16(object, 2u);
}

SOR3_ADDR(k_second_boxes, 0x018F68, 0x019DBA, 0x018F68);
SOR3_ADDR(k_second_speeds, 0x019028, 0x019E7A, 0x019028);

/* @routine $018E9A
 * The first state of the other kind: its values by level, and one of two ways to come in. */
void sor3_foe_18e9a(uint32_t object) {
    for (uint32_t i = 0xAEu; i <= 0xCCu; i += 2u) sor3_w16(object + i, 0u);
    set_bits(object + 0xDEu, 0x14u);
    copy(object + 0xE0u, level_data(object, SOR3_ED(k_second_boxes), 0x20u), 0x20u);
    copy(object + 0xC2u, level_data(object, SOR3_ED(k_second_speeds), 12u), 12u);
    clear_bits(object + 0x58u, 0x80u);
    set_bits(object + 0x1Eu, 0x84u);
    sor3_w32(0xFFF720, 0x4FC00082u);
    sor3_w16(object + 0x30u, 4u);
    if (sor3_r16(object + 0xCEu) != 0u) {
        sor3_w16(object + 0xCEu, 0u);
        sor3_w16(object + 0xD0u, 0u);
        sor3_w16(object + 0xD2u, 0u);
        sor3_w16(object + 0xD4u, 0x96u);
        set_bits(object + 0xBFu, 1u);
        clear_bits(object + 0x1Eu, 0x80u);
        set_bits(object + 0x5Au, 0x80u);
        state(object, 0x48u, 0x36u);
    } else {
        clear_bits(object + 0xBFu, 1u);
        set_bits(object + 0x5Au, 0x90u);
        state(object, 0x42u, 0x34u);
    }
}

/* The speed, what it was before, and what it loses a frame: a longword each. */
SOR3_ADDR(k_leap, 0x0193D4, 0x01A226, 0x0193D4);

/* @routine $01939C
 * Wait for a time, then leap. */
void sor3_foe_1939c(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((int16_t)left >= 0) return;
    clear_bits(object + 0x1Eu, 2u);
    sor3_w16(object + 0x44u, (uint16_t)(sor3_r16(object + 0x44u) + 0x28u));
    const uint8_t *const leap = sor3_data(SOR3_ED(k_leap), 12u);
    sor3_w32(object + 0x48u, sor3_be32(leap));
    sor3_w32(object + 0x4Cu, sor3_be32(leap + 4));
    sor3_w32(object + 0xBAu, sor3_be32(leap + 8));
    state(object, 0x4Cu, 0x38u);
}

/* @routine $0193E0
 * The leap gets slower until it stands. */
void sor3_foe_193e0(uint32_t object) {
    sor3_w32(object + 0x54u, sor3_r32(object + 0x4Cu));
    const uint32_t speed = sor3_r32(object + 0x48u) - sor3_r32(object + 0xBAu);
    sor3_w32(object + 0x48u, speed);
    sor3_w32(object + 0x50u, speed);
    if (speed != 0u) return;
    sor3_w16(object + 0xD0u, 0x28u);
    sor3_w16(object, 0x4Eu);
}

/* @routine $0194B4 */
void sor3_foe_194b4(uint32_t object) {
    set_bits(object + 0x1Eu, 2u);
    if (sor3_r16(0xFF886C) != 0u) return;
    sor3_w16(object + 0xD0u, 0x30u);
    sor3_w16(object, 0x56u);
}

/* @routine $019E7A
 * Let go of the other object (+$5E), or turn round with it. */
void sor3_foe_19e7a(uint32_t object) {
    set_bits(object + 0xDEu, 1u);
    const uint32_t other = sor3_r16_address(object + 0x5Eu);
    clear_bits(object + 0x58u, 0x80u);
    if (other != 0u) clear_bits(other + 0x58u, 0x80u);
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    set_bits(object + 0x58u, 0x80u);
    if (other != 0u) set_bits(other + 0x58u, 0x80u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    sor3_w32(object + 0x48u, 0u);
    sor3_w16(object + 0x0Eu, ((sor3_r16(object + 0x0Eu) & 1u) | 0x0Au) ^ 1u);
    sor3_w16(object, 0x1Cu);
    sor3_w16(object + 0x68u, 0x0Au);
}

/* @routine $01A58E */
void sor3_foe_1a58e(uint32_t object) {
    sor3_w8(0xFFF508, 1u);
    set_bits(object + 0xDEu, 1u);
    if ((sor3_r8(object + 0xBFu) & 1u) == 0u) {
        sor3_w16(object + 0xCEu, 0u);
        sor3_w16(object + 0xD0u, 0x50u);
        sor3_w16(object, 0x58u);
        return;
    }
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xCEu) - 1u);
    sor3_w16(object + 0xCEu, left);
    if ((int16_t)left < 0) sor3_w8(0xFFF60D, 1u);
}
