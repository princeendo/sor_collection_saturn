#include <stddef.h>

#include "sor3_b006.h"

/* @routine $00E4B4
 * Whether each player is out of the game, or stands (frame 0 or $38). */
bool sor3_players_idle(void) {
    for (uint32_t player = 0xFFDF00u; player <= 0xFFE000u; player += 0x100u) {
        if (sor3_r16(player) >= 0x5Au) continue;
        const uint16_t frame = sor3_r16(player + 0x0Eu) & 0xFFFEu;
        if (frame != 0u && frame != 0x38u) return false;
    }
    return true;
}

static bool is_first(uint32_t object) { return (object & 0xFFFFu) == 0xDF00u; }

/* @routine $00E500 */
void sor3_player_e500(uint32_t object) {
    sor3_w8(is_first(object) ? 0xFFEA1E : 0xFFEA9E, 2u);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 2u);
}

/* @routine $00E66C
 * Nothing. */
void sor3_player_e66c(uint32_t object) { (void)object; }

/* @routine $00E68A
 * Nothing. */
void sor3_player_e68a(uint32_t object) { (void)object; }

SOR3_ADDR(k_letters, 0x00EF96, 0x00FD18, 0x00EF96);

/* @routine $00EF04
 * @routine $00FF4A
 * Draw the chosen letter (+$6A) of a player's name at his column (+$68: 0, 2, 4), from what he
 * has there (+$F1). */
void sor3_name_letter_draw(uint32_t object) {
    const uint16_t column = sor3_r16(object + 0x68u);
    const uint16_t field = (uint16_t)((column >> 1) + 0xF1u);
    sor3_w8(object + 0x6Bu, sor3_r8(object + (uint32_t)(int32_t)(int16_t)field));
    const int32_t place = (int16_t)(uint16_t)((is_first(object) ? 0x18u : 0x42u) + column);
    const uint32_t line = sor3_r8(0xFF8819) == 0u ? 0x61800003u : 0x41800003u;
    sor3_dev_write(SOR3_VDP_CTRL, line + ((uint32_t)place << 16 | ((uint32_t)place >> 16)), 4u);
    const uint16_t letter = sor3_r16(object + 0x6Au);
    const uint8_t cell = *sor3_data(SOR3_ED(k_letters) + (uint32_t)(int32_t)(int16_t)letter, 1u);
    sor3_dev_write(SOR3_VDP_DATA, (uint16_t)(((letter & 0xFF00u) | cell) + 0x86B5u), 2u);
}

/* @routine $00F0F6
 * Keep a player's points in his record, with the stage and the character, if they are not less. */
void sor3_score_keep(uint32_t object) {
    const uint32_t record = is_first(object) ? 0xFFFB36u : 0xFFFB46u;
    const uint32_t points = sor3_r32(object + 0x80u);
    if (points < sor3_r32(record)) return;
    sor3_w32(record, points);
    const uint8_t stage = sor3_r8(0xFFFB05);
    sor3_w8(record + 4u, stage < 7u ? stage : 6u);
    const uint8_t who = sor3_r8(object + 0x1Fu);
    sor3_w8(record + 5u, who == 0x11u ? 7u : who);
    for (uint32_t i = 6u; i < 9u; i++) sor3_w8(record + i, 0u);
    sor3_w8(record + 9u, sor3_r8(0xFFFB15));
    sor3_w16(record + 0x0Au, sor3_r16(object + 0x94u));
    sor3_w32(record + 0x0Cu, 0u);
}

/* @routine $00F148
 * @routine JP $00FE4C
 * Whether a player's points are more than one of the best ten's. Japan asks with what he has,
 * the others with his record. */
bool sor3_score_ranks(uint32_t object) {
    SOR3_VALUE(uint32_t, k_last, 0xFFFFD0u, 0xFFFFC0u, 0xFFFFD0u);
    const uint32_t points = sor3_r32(sor3_edition == SOR3_JP ? object + 0x80u
                                     : is_first(object) ? 0xFFFB36u : 0xFFFB46u);
    for (uint32_t i = 0u; i < 10u; i++) {
        if (points > sor3_r32(SOR3_ED(k_last) - 0x10u * i)) return true;
    }
    return false;
}

/* For each character a byte. */
SOR3_ADDR_ALL(k_times_f914, 0x00F92A);

/* @routine $00F914 */
unsigned sor3_player_f914(uint32_t object) {
    const uint32_t kind = (uint32_t)(int32_t)(int16_t)(uint16_t)(sor3_r16(object + 0x0Cu) >> 1);
    sor3_w8(object + 0xE4u, *sor3_data(k_times_f914 + kind, 1u));
    sor3_w8(object + 0x9Bu, 1u);
    return 1u;
}

typedef unsigned (*input_t)(uint32_t, uint16_t, uint16_t *);

/* @routine $00F9CA
 * The special moves of the player's character: the first part opens 20 frames, then each move
 * that the character has looks for its next part. */
unsigned sor3_player_input(uint32_t object, uint32_t pressed, uint16_t pads, uint16_t *held) {
    static const input_t k_moves[7][3] = {
        [2] = {sor3_input_up_back_ahead, sor3_input_back_up, sor3_input_ahead_twice},
        [3] = {sor3_input_back_down_ahead, sor3_input_down_ahead, sor3_input_ahead_twice},
        [4] = {sor3_input_down_ahead_up, sor3_input_ahead_up, sor3_input_ahead_twice},
        [5] = {sor3_input_up_ahead_back, sor3_input_ahead_down, sor3_input_ahead_twice},
    };
    if (sor3_r16(object) != 2u) {
        sor3_w8(object + 0xC0u, 0u);
        sor3_w8(object + 0xB5u, 0u);
        return 0u;
    }
    const input_t *const moves = k_moves[sor3_index(0x00F9E4u, sor3_r16(object + 0xCu), 2u, 7u)];
    if (moves[0] == NULL) return 0u; /* the original has such an entry: a return */
    if ((sor3_r8(object + 0xC0u) & 1u) == 0u) {
        if ((pressed & 4u) == 0u) {
            sor3_w8(object + 0xC0u, 0u);
            return 0u;
        }
        sor3_w8(object + 0xC0u, sor3_r8(object + 0xC0u) | 1u);
        sor3_w8(object + 0xC1u, 20u);
        *held &= 0xF0F0u;
        return 0u;
    }
    *held &= 0xF0F0u;
    const uint8_t left = (uint8_t)(sor3_r8(object + 0xC1u) - 1u);
    sor3_w8(object + 0xC1u, left);
    if (left == 0u) {
        sor3_w8(object + 0xC0u, 0u);
        return 0u;
    }
    for (unsigned i = 0u; i < 3u; i++) {
        const unsigned skip = moves[i](object, pads, held);
        if (skip != 0u) return skip - 1u;
    }
    return 0u;
}

/* For each weapon the place of its list: 14 bytes of DMA registers in each 16. */
SOR3_ADDR(k_weapon_tiles, 0x0100BA, 0x010A82, 0x0100BA);

/* The last two words of a DMA go by way of $F700; then wait for its end. */
static void dma_go(uint32_t command) {
    sor3_w32(0xFFF700, command);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r16(0xFFF700), 2u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_r16(0xFFF702), 2u);
    while ((sor3_dev_read(SOR3_VDP_CTRL, 2u) & 2u) != 0u) { }
    sor3_dev_write(0xA11100u, 0u, 2u);
}

/* @routine $010006
 * Send a player's new tiles, and those of a new weapon, with the Z80 stopped. */
void sor3_player_tiles(uint32_t object, uint32_t command) {
    uint32_t flags = sor3_r8(object + 0x1Eu);
    sor3_w8(object + 0x1Eu, (uint8_t)(flags & 0xDFu));
    if ((flags & 0x20u) != 0u) {
        const uint32_t length = sor3_r16(object + 0x84u);
        const uint8_t *const source = sor3_data(sor3_r32(object + 0x78u), 6u);
        sor3_dev_write(0xA11100u, 0x100u, 2u);
        sor3_dev_write(SOR3_VDP_CTRL, (0x9400u + (length >> 8)) << 16 | (0x9300u + (length & 0xFFu)), 4u);
        sor3_dev_write(SOR3_VDP_CTRL, sor3_be32(source), 4u);
        sor3_dev_write(SOR3_VDP_CTRL, sor3_be16(source + 4), 2u);
        dma_go(command);
    }
    flags = sor3_r8(object + 0x1Eu);
    if ((flags & 0x10u) == 0u) return;
    sor3_w8(object + 0x1Eu, (uint8_t)(flags & 0xBFu));
    if ((flags & 0x40u) == 0u) return;
    const uint32_t table = SOR3_ED(k_weapon_tiles);
    const uint32_t list = table + (uint32_t)(int32_t)(int16_t)sor3_be16(sor3_data(table + sor3_r8(object + 0x87u), 2u));
    const uint32_t item = (uint32_t)((int32_t)sor3_r8(object + 0x88u) - 1) * 16u;
    const uint8_t *const registers = sor3_data(list + item, 14u);
    sor3_dev_write(0xA11100u, 0x100u, 2u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_be32(registers), 4u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_be32(registers + 4), 4u);
    sor3_dev_write(SOR3_VDP_CTRL, sor3_be16(registers + 8), 2u);
    dma_go(sor3_be32(registers + 10));
}
