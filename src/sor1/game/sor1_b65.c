/* Batch 65: a player's name for the score table. */
#include "sor1_game.h"

enum { STATE = 0x30, PLAYING = 0xFFFF18 };

static bool is_first(uint32_t player) { return (player & 0xFFFFu) == 0xB800u; }
static void add16(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }
static void bits_set(uint32_t at, uint8_t bits) { sor1_w8(at, sor1_r8(at) | bits); }
static void bits_clear(uint32_t at, uint8_t bits) { sor1_w8(at, (uint8_t)(sor1_r8(at) & ~(uint32_t)bits)); }
static void next_state(uint32_t object) { sor1_w8(object + STATE, sor1_r8(object + STATE) + 1u); }
/* Clear the first or the second player's lines of the panel. */
static void cells_off(bool first) {
    if (first) sor1_panel_cells_off_1();
    else sor1_panel_cells_off_2();
}

/* @inside $0056F6: the letters' cells, and the first letter, $C frames to a step. */
static void name_start(uint32_t player) {
    const bool first = is_first(player);
    const uint32_t cells = first ? 0xFF605Au : 0xFF608Eu;
    cells_off(first);
    sor1_panel_name(player);
    bits_set(player + 1u, 0x41u);
    sor1_w32(cells, 0x07CE07C1u);
    sor1_w32(cells + 4u, 0x07CD07C5u);
    sor1_w16(cells + 16u, 0x07E8u);
    sor1_w32(player + 0x60u, 0u);
    sor1_w32(player + 0x6Au, 0u);
    sor1_w16(player + 0x6Eu, 0u);
    sor1_w32(first ? 0xFFFF0Cu : 0xFFFF14u, 0u);
    sor1_panel_letter(player);
    sor1_w32(player + 0x64u, 0x000C000Cu);
    bits_clear(PLAYING, first ? 1u : 2u);
    next_state(player);
}

/* @inside $012784: a player's score to the last of the ten records at $FFFF4A, marked with bit 7
 * or 6 as his, the only one so marked, and the records in order. */
static void score_record(uint32_t player) {
    const uint32_t record = 0xFFFFB6u, score = is_first(player) ? 0xFFFF08u : 0xFFFF10u;
    const uint8_t mark = is_first(player) ? 0x80u : 0x40u;
    bits_set(score, mark);
    sor1_w32(record, sor1_r32(score));
    sor1_w16(record + 4u, (uint16_t)(sor1_r16(0xFFFF02u) + 1u));
    sor1_w32(record + 6u, sor1_r32(score + 4u));
    sor1_w16(record + 10u, sor1_r16(0xFFFFC6u));
    for (uint32_t at = 0xFFFF4Au; at < record; at += 12u) bits_clear(at, mark);
    sor1_scores_sort();
}

/* The letter +$62 of place +$60 (0, 2 or 4) is kept at +$6A. */
static uint32_t kept(uint32_t player) { return player + 0x6Au + sor1_r16(player + 0x60u); }

/* @inside $0057D2 */
static void name_step(uint32_t player) {
    const uint8_t pressed = sor1_r8(player + 0x55u);
    bool done = (pressed & 0x80u) != 0u;
    if (!done && (pressed & 0x10u) != 0u && sor1_r16(player + 0x60u) != 0u) {
        sor1_panel_letter(player);
        sor1_w16(kept(player), sor1_r16(player + 0x62u));
        add16(player + 0x60u, 0xFFFEu);
        sor1_w16(player + 0x62u, sor1_r16(kept(player)));
    }
    if (!done && (pressed & 0x60u) != 0u) {
        const uint32_t name = is_first(player) ? 0xFFFF0Du : 0xFFFF15u;
        sor1_panel_letter(player);
        sor1_w16(kept(player), sor1_r16(player + 0x62u));
        sor1_w8(name + (sor1_r16(player + 0x60u) >> 1), sor1_r8(player + 0x63u) + 1u);
        done = sor1_r16(player + 0x62u) == 0x1Au;
        if (!done) {
            add16(player + 0x60u, 2u);
            done = sor1_r16(player + 0x60u) >= 6u;
        }
        if (!done) sor1_w16(player + 0x62u, sor1_r16(kept(player)));
    }
    if (done) {
        if (sor1_r16(0xFFFF00u) == 0x1Au) {
            sor1_w8(player + STATE, 2u);
        } else {
            bits_set(PLAYING, is_first(player) ? 1u : 2u);
            bits_clear(player + 0x4Bu, 0x80u);
            sor1_w8(player + STATE, 0u);
        }
        score_record(player);
        return;
    }
    /* left and right: when pressed, and, while held, at every second turn of the blink */
    uint8_t way = pressed & 0x0Cu;
    if (way == 0u && sor1_r16(player + 0x66u) == 1u && (sor1_r8(player + 0x69u) & 1u) != 0u) {
        way = sor1_r8(player + 0x54u) & 0x0Cu;
    }
    if (way != 0u) {
        const uint16_t letter = sor1_r16(player + 0x62u);
        uint16_t next;
        if ((way & 4u) == 0u) next = letter + 1u >= 0x1Bu ? 0u : (uint16_t)(letter + 1u);
        else next = letter == 0u ? 0x1Au : (uint16_t)(letter - 1u);
        sor1_w16(player + 0x62u, next);
    }
    add16(player + 0x66u, 0xFFFFu);
    if (sor1_r16(player + 0x66u) == 0u) {
        sor1_w16(player + 0x66u, sor1_r16(player + 0x64u));
        sor1_w8(player + 0x69u, sor1_r8(player + 0x69u) ^ 1u);
    }
    sor1_panel_letter(player);
    if ((sor1_r8(player + 0x69u) & 1u) == 0u) {
        sor1_w16((is_first(player) ? 0xFF6064u : 0xFF6098u) + sor1_r16(player + 0x60u), 0x06D7u);
    }
}

/* @routine $0056E6
 * A player's name for the score table, three letters: left and right turn them, A or C goes on, B
 * goes back, Start or the end sign ends it. The score then goes to the table, and the player's
 * state to 0 again, or, on the screen $1A of $FFFF00, to 2. */
void sor1_name_entry(uint32_t player) {
    switch (sor1_r8(player + STATE)) {
    case 0u: name_start(player); break;
    case 1u: name_step(player); break;
    default: break;
    }
}
