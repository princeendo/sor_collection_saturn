/* Batch 80: a player who is out of the game: the question to continue, the way back in for a credit,
 * and the wait for the game over. */
#include "sor1_game.h"

enum { STATE = 0x30, PLAYING = 0xFFFF18 };

static bool is_first(uint32_t player) { return (player & 0xFFFFu) == 0xB800u; }
static void add16(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }
static void bits_set(uint32_t at, uint8_t bits) { sor1_w8(at, sor1_r8(at) | bits); }
static void bits_clear(uint32_t at, uint8_t bits) { sor1_w8(at, (uint8_t)(sor1_r8(at) & ~(uint32_t)bits)); }
static void next_state(uint32_t object) { sor1_w8(object + STATE, sor1_r8(object + STATE) + 1u); }
static bool count8(uint32_t at) {
    const uint8_t left = (uint8_t)(sor1_r8(at) - 1u);
    sor1_w8(at, left);
    return left == 0u;
}
/* Clear the first or the second player's lines of the panel. */
static void cells_off(bool first) {
    if (first) sor1_panel_cells_off_1();
    else sor1_panel_cells_off_2();
}

/* What the first and the second player have: his credits, chosen man, the flag that he is out, his
 * bit of $FFFF18, and the panel's cells for the texts. */
typedef struct {
    uint32_t credits, who, out;
    uint8_t bit;
    uint32_t line_1, line_2;
} side_t;
static const side_t SIDES[2] = {{0xFFFF1Au, 0xFFFF1Eu, 0xFFFF22u, 1u, 0xFF600Eu, 0xFF605Eu},
                                {0xFFFF1Cu, 0xFFFF1Fu, 0xFFFF25u, 2u, 0xFF6042u, 0xFF6092u}};
static const side_t *side_of(uint32_t player) { return &SIDES[is_first(player) ? 0 : 1]; }

enum { GAME_OVER = 0x011754, CONTINUE_NEW_GAME = 0x0054E8, CONTINUE_GAME_OVER = 0x00550A };

/* Two texts, one empty cell between them. */
static void text_two(uint32_t text, uint32_t to) {
    const sor1_text_cells_t at = sor1_text_cells(text, to);
    (void)sor1_text_cells(at.text, at.to + 2u);
}

/* Ask a player to continue: `state` and its counts, the credits left and the three texts. */
static void ask(uint32_t player, const side_t *side, uint8_t state, uint32_t text) {
    sor1_w8(player + STATE, state);
    sor1_w16(player + 0x60u, 0x0808u);
    cells_off(side == &SIDES[0]);
    sor1_w16(side->line_1 + 0x12u, (uint16_t)(sor1_r16(side->credits) + 0x07DBu));
    text_two(sor1_text_cells(text, side->line_1).text, side->line_2);
}

/* @inside $0055C6: out while the other plays: ask, if he has a credit. */
static void ask_or_end(uint32_t player) {
    const side_t *side = side_of(player);
    bits_clear(PLAYING, side->bit);
    if (sor1_r16(side->credits) != 0u) {
        ask(player, side, is_first(player) ? 8u : 0x0Du, CONTINUE_GAME_OVER);
        return;
    }
    sor1_object_end(player);
    sor1_w8(side->out, 1u);
    cells_off(is_first(player));
}

/* @inside $005432: a player who is out, by who played ($FFFF18) till now: with one alone, "game
 * over" for $FA frames, or the question if he has a credit. */
static void out(uint32_t player) {
    const uint8_t playing = sor1_r8(PLAYING);
    if (playing == 0u) {
        cells_off(is_first(player));
        return;
    }
    if (playing != 3u) {
        const side_t *side = &SIDES[playing - 1u];
        bits_clear(PLAYING, side->bit);
        if (sor1_r8(is_first(player) ? 0xFFB880u : 0xFFB800u) == 0u) {
            if (sor1_r16(side->credits) != 0u) {
                const bool alone = playing == 1u && sor1_r8(SIDES[1].out) == 0u;
                ask(player, side, 4u, alone ? CONTINUE_NEW_GAME : CONTINUE_GAME_OVER);
                return;
            }
            if (playing == 2u) {
                sor1_object_end(player);
                bits_set(player + 1u, 0x41u);
                sor1_w8(player, 0x0Fu);
                sor1_w8(player + STATE, 1u);
            }
            sor1_w8(player + 0x60u, 0xFAu);
            sor1_w8(side->out, playing);
            cells_off(playing == 1u);
            text_two(GAME_OVER, side->line_2 - 4u);
            return;
        }
    }
    ask_or_end(player);
}

/* @inside $005256 */
static void out_start(uint32_t player) {
    sor1_object_end(player);
    bits_set(player + 1u, 0x41u);
    sor1_w8(player, 0x0Fu);
    sor1_state_next_0(player, 0x049AE0u, 0u);
    out(player);
}

/* @inside $005278 */
static void out_wait(uint32_t player) {
    if (sor1_r8(player + STATE) == 1u) {
        const uint8_t begun = sor1_r8(0xFFFA4Cu);
        sor1_w8(0xFFFA4Cu, begun | 1u);
        if ((begun & 1u) == 0u) sor1_sound_queue(0x82u);
    }
    if (count8(player + 0x60u)) next_state(player);
}

/* @inside $00529A */
static void out_end(uint32_t player) {
    (void)player;
    sor1_w8(0xFFFA4Bu, 1u);
    sor1_w16(0xFFFB0Cu, 0x40u);
    sor1_w8(0xFFFA71u, 1u);
}

/* @inside $0052AE: up and down change the answer (+$63, 1 for the lower), whose mark blinks;
 * A, B, C or Start gives it. */
static void choose(uint32_t player) {
    const uint32_t marks = is_first(player) ? 0xFF600Au : 0xFF603Eu;
    const uint8_t pressed = sor1_r8(is_first(player) ? 0xFFFC05u : 0xFFFC09u);
    if ((pressed & 3u) != 0u) {
        sor1_w8(player + 0x63u, sor1_r8(player + 0x63u) ^ 1u);
        sor1_sound_queue(0xB9u);
    }
    if (count8(player + 0x60u)) {
        sor1_w8(player + 0x60u, sor1_r8(player + 0x61u));
        sor1_w8(player + 0x62u, sor1_r8(player + 0x62u) ^ 1u);
    }
    sor1_w16(marks, 0x06D7u);
    sor1_w16(marks + 0x50u, 0x06D7u);
    sor1_w16(marks + (sor1_r8(player + 0x63u) != 0u ? 0x50u : 0u), sor1_r8(player + 0x62u) != 0u ? 0x06D7u : 0x07E7u);
    if ((pressed & 0xF0u) != 0u) next_state(player);
}

/* A player back in the game for a credit; $00541A is its end. */
static void come_in(uint32_t player, const side_t *side) {
    add16(side->credits, 0xFFFFu);
    sor1_object_end(player);
    sor1_w8(player, 1u);
    sor1_w8(player + 0x50u, sor1_r8(side->who));
    bits_set(player + 0x59u, 4u);
    bits_set(PLAYING, side->bit);
    const uint32_t lives = is_first(player) ? 0xFFFF26u : 0xFFFF27u;
    sor1_w8(lives, 0u);
    sor1_player_lives_start(player, lives);
    sor1_player_frame(player);
}

/* @inside $005334: the answer with nobody else in the game: no takes the credits and starts
 * again. */
static void answer_alone(uint32_t player) {
    const side_t *side = side_of(player);
    if (sor1_r8(player + 0x63u) == 0u) {
        come_in(player, side);
        return;
    }
    sor1_w16(side->credits, 0u);
    sor1_w8(player + STATE, 0u);
    sor1_w8(side->out, 1u);
}

/* @inside $005388: both out: the wait. */
static void both_out(uint32_t player) {
    if (sor1_r8(SIDES[0].out) == 0u || sor1_r8(SIDES[1].out) == 0u) return;
    sor1_w8(player + 0x60u, 0xFAu);
    sor1_w8(player + STATE, 1u);
}

static void answer(uint32_t player, uint32_t number) {
    const side_t *side = &SIDES[number];
    if (sor1_r8(player + 0x63u) == 0u) {
        come_in(player, side);
        return;
    }
    sor1_w16(side->credits, 0u);
    next_state(player);
    sor1_w8(side->out, 1u);
    cells_off(number == 0u);
}
/* @inside $0053A2 */
static void answer_first(uint32_t player) { answer(player, 0u); }
/* @inside $0053E0 */
static void answer_second(uint32_t player) { answer(player, 1u); }

/* @routine $005218
 * A type $F, a player who is out: he gives his name if bit 7 of +$4B asks for it, else is asked
 * to continue, and comes back in for a credit, or waits till the game is over. */
void sor1_player_out(uint32_t player) {
    if (sor1_r16(0xFFFA1Au) != 0u) return;
    sor1_player_buttons(player);
    if ((sor1_r8(player + 0x4Bu) & 0x80u) != 0u) {
        sor1_name_entry(player);
        return;
    }
    switch (sor1_r8(player + STATE)) {
    case 0u: out_start(player); break;
    case 1u: out_wait(player); break;
    case 2u: out_end(player); break;
    case 4u: choose(player); break;
    case 5u: answer_alone(player); break;
    case 6u: out_wait(player); break;
    case 7u: both_out(player); break;
    case 8u: choose(player); break;
    case 9u: answer_first(player); break;
    case 10u: both_out(player); break;
    case 11u: out_wait(player); break;
    case 12u: both_out(player); break;
    case 13u: choose(player); break;
    case 14u: answer_second(player); break;
    case 15u: both_out(player); break;
    default: sor1_outside_slice(0x005218u); break; /* state 3 has no routine in the table at $005236 */
    }
}
