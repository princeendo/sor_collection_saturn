/* Batch 18: the best scores' order, the panel's text and score cells, tile blocks. */
#include "sor1_game.h"

/* Work RAM records of the best scores: 12 bytes each, the best first. */
enum { SCORES = 0xFFFF4A, SCORE_BYTES = 12, SCORE_COUNT = 10 };

/* Whether the record at `a` goes before the one at `b`: by the score (bits 31 and 30
 * are marks), then the word at +$A, then the one at +4. */
static bool goes_before(uint32_t a, uint32_t b) {
    const uint32_t score_a = sor1_r32(a) & 0x3FFFFFFFu, score_b = sor1_r32(b) & 0x3FFFFFFFu;
    if (score_a != score_b) return score_a > score_b;
    const uint16_t second_a = sor1_r16(a + 0x0Au), second_b = sor1_r16(b + 0x0Au);
    if (second_a != second_b) return second_a > second_b;
    return sor1_r16(a + 4u) > sor1_r16(b + 4u);
}

/* @routine $0127BA
 * Sort the ten records at $FFFF4A, the best first. */
void sor1_scores_sort(void) {
    const uint32_t end = SCORES + SCORE_COUNT * SCORE_BYTES;
    for (uint32_t at = SCORES; at + SCORE_BYTES < end; at += SCORE_BYTES) {
        for (uint32_t with = at + SCORE_BYTES; with < end; with += SCORE_BYTES) {
            if (!goes_before(with, at)) continue;
            for (uint32_t i = 0; i < SCORE_BYTES; i += 4u) {
                const uint32_t kept = sor1_r32(at + i);
                sor1_w32(at + i, sor1_r32(with + i));
                sor1_w32(with + i, kept);
            }
        }
    }
}

/* @routine $011708
 * Cells to `to` from a text: its last byte's number, the first cell's number, then a
 * byte a cell; a negative byte ends it early. Callers go on from both addresses: the
 * text after the last byte read (A3), and the next cell (A2). */
sor1_text_cells_t sor1_text_cells(uint32_t text, uint32_t to) {
    const uint8_t *head = sor1_data(text, 4u);
    const uint16_t first = sor1_be16(head + 2);
    sor1_text_cells_t at = {text + 4u, to};
    for (uint32_t left = sor1_be16(head) + 1u; left != 0u; left--) {
        const uint8_t letter = sor1_data(at.text++, 1u)[0];
        if ((letter & 0x80u) != 0u) break;
        sor1_w16(at.to, (uint16_t)(first + letter));
        at.to += 2u;
    }
    return at;
}

/* @routine $002B38
 * A player's state that only falls: a jump to $00389A. */
void sor1_state_fall(uint32_t player) { sor1_gravity(player); }

/* @routine $0078AE
 * Block `block` of `blocks` (8 bytes: two cells of the upper row, two of the lower)
 * four times side by side at `to`, in front (bit 15 of each cell). The lower row is
 * `row` + 4 bytes after the upper one. Callers go on from the address after (A4). */
uint32_t sor1_block_four(uint32_t blocks, uint16_t block, uint32_t to, uint16_t row) {
    const uint8_t *cells = sor1_data(blocks + (uint32_t)(int16_t)(uint16_t)(block << 3), 8u);
    for (uint32_t i = 0; i < 4u; i++) {
        sor1_w32(to, sor1_be32(cells) | 0x80008000u);
        to += 4u;
        sor1_w32(to + (uint32_t)(int16_t)row, sor1_be32(cells + 4) | 0x80008000u);
    }
    return to;
}

static bool is_first(uint32_t player) { return (player & 0xFFFFu) == 0xB800u; }

/* @routine $01177A
 * A player's six score digits, from $FFFF09 or $FFFF11, as cells of the panel at
 * $FF600A. The original enters here with the second player's address in A0, and at
 * $011774 with the first one's; the caller uses it after. */
void sor1_score_cells(uint32_t player) {
    const uint32_t from = is_first(player) ? 0xFFFF09u : 0xFFFF11u;
    uint32_t to = 0xFF600Au + (is_first(player) ? 8u : 0x3Cu);
    for (uint32_t i = 0; i < 3u; i++, to += 4u) {
        const uint8_t digits = sor1_r8(from + i);
        sor1_w16(to, (uint16_t)(0x07DBu + (digits >> 4)));
        sor1_w16(to + 2u, (uint16_t)(0x07DBu + (digits & 15u)));
    }
}

/* @routine $0117BC
 * A player's four cells of the text at $0117EC or $0117F4 in the panel at $FF600A. */
void sor1_player_label(uint32_t player) {
    const bool first = is_first(player);
    const uint8_t *text = sor1_data(first ? 0x0117ECu : 0x0117F4u, 8u);
    const uint32_t to = 0xFF600Au + (first ? 0u : 0x34u);
    for (uint32_t i = 0; i <= sor1_be16(text); i++) sor1_w16(to + i * 2u, (uint16_t)(sor1_be16(text + 2) + text[4u + i]));
}
