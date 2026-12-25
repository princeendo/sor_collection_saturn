/*
 * SoR1's controls, pause and part of SOR_COLL_01 (M3.3-user). The platform calls these
 * between frames; the game's code is unchanged, and stays on its three-button pad.
 */
#include "sat_pad.h"
#include "sor1_game.h"
#include "sor1_sat.h"

enum {
    MODE = 0xFFFF00,    /* word */
    STAGE = 0xFFFF02,   /* word, 0-7 */
    PLAYING = 0xFFFF18, /* bit 0 player 1, bit 1 player 2 */
    WHO = 0xFFFF1E,     /* a byte each: the character, 0-2 */
    DEMO = 0xFFFF2A,
    TABLE = 0xFFFF4A,   /* the best scores */
    BUTTONS = 0xFFFFC8, /* word: the control option, which turns A, B and C round in play ($00568A) */
    PAUSED = 0xFFFA46,
    ROWS = 10, ROW = 12,
    BEST_SCORE = 39999999, /* the two top bits of a row mark whose it is */
    END_SIGN = 0x1B,       /* in a name, till the score screen clears it */
    ALL_CLEAR = 0xFF,      /* in place of the stage 1-8: the name was given after the last one ($0189D6) */
    MENU = 0x10, OPTIONS = 0x12, PLAY = 0x16, BONUS = 0x1A,
    BACK = SAT_ACT_B | SAT_ACT_C,
};

static bool s_changed;
static uint16_t s_mode;

/* The back attack is B and C together. Under control option 1 or 2 the game turns the buttons
 * round, and B+C pressed would call the police car: so press the two that become B+C. */
uint16_t sor1_user_actions(uint16_t raw, uint8_t profile, const uint8_t btn_map[8]) {
    const uint16_t option = sor1_r16(BUTTONS);
    uint16_t actions = 0u;
    for (uint32_t button = SAT_BTN_L; button <= SAT_BTN_RIGHT; button <<= 1) {
        uint16_t one = (raw & button) != 0u ? sat_pad_map((uint16_t)button, profile, btn_map) : 0u;
        if (one == BACK && option != 0u) one = SAT_ACT_A | (option == 1u ? SAT_ACT_B : SAT_ACT_C);
        actions |= one;
    }
    return actions;
}

bool sor1_user_paused(void) { return sor1_r8(PAUSED) != 0u; }

/* The menu's Resume is port 1's Start; with player 2 alone the game hears only port 2's. */
void sor1_user_resume(uint16_t actions[2]) {
    if ((sor1_r8(PLAYING) & 1u) != 0u) return;
    actions[1] = actions[0];
    actions[0] = 0u;
}

/* --- the best scores: ten rows of the score in BCD, the stage reached, the name, the level --- */

static bool row_good(const sat_save_score_t *s) {
    const uint32_t stage = s->initials[3] >> 4, level = s->initials[3] & 15u;
    for (uint32_t i = 0; i < 3u; i++) {
        if (s->initials[i] != ' ' && (s->initials[i] < 'A' || s->initials[i] > 'Z')) return false;
    }
    return s->score <= BEST_SCORE && ((stage >= 1u && stage <= 8u) || stage == (ALL_CLEAR & 15u)) && level <= 3u;
}

static bool rows_out(sat_save_score_t rows[ROWS]) {
    bool changed = false;
    for (uint32_t r = 0; r < ROWS; r++) {
        const uint32_t at = TABLE + r * ROW, bcd = sor1_r32(at) & 0x3FFFFFFFu;
        sat_save_score_t s = { 0 };
        for (int shift = 28; shift >= 0; shift -= 4) s.score = s.score * 10u + (bcd >> shift & 15u);
        for (uint32_t i = 0; i < 3u; i++) {
            const uint8_t letter = sor1_r8(at + 7u + i);
            s.initials[i] = letter == 0u || letter >= END_SIGN ? ' ' : (uint8_t)('A' + letter - 1u);
        }
        s.initials[3] = (uint8_t)(sor1_r8(at + 5u) << 4 | sor1_r8(at + 11u));
        for (uint32_t i = 0; i < 4u; i++) changed = changed || s.initials[i] != rows[r].initials[i];
        changed = changed || s.score != rows[r].score;
        rows[r] = s;
    }
    return changed;
}

void sor1_user_start(sat_save_t *save, uint8_t edition) {
    sat_save_score_t *const rows = save->scores[edition];
    for (uint32_t r = 0; r < ROWS; r++) {
        if (!row_good(&rows[r])) continue; /* the cartridge's stays: all ten in a record that has none yet */
        const uint32_t at = TABLE + r * ROW, stage = rows[r].initials[3] >> 4;
        uint32_t bcd = 0u, score = rows[r].score;
        for (uint32_t shift = 0; shift < 32u; shift += 4u, score /= 10u) bcd |= score % 10u << shift;
        sor1_w32(at, bcd);
        sor1_w16(at + 4u, stage == (ALL_CLEAR & 15u) ? ALL_CLEAR : stage);
        for (uint32_t i = 0; i < 3u; i++) {
            const uint8_t c = rows[r].initials[i];
            sor1_w8(at + 7u + i, c == ' ' ? 0u : (uint8_t)(c - 'A' + 1u));
        }
        sor1_w16(at + 10u, rows[r].initials[3] & 15u);
    }
    sor1_scores_sort();
    (void)rows_out(rows); /* the table as it now stands */
}

bool sor1_user_changed(sat_save_t *save, uint8_t edition) {
    const bool changed = rows_out(save->scores[edition]) || s_changed;
    s_changed = false;
    return changed;
}

bool sor1_user_frame(sat_save_t *save, uint8_t edition, uint8_t start_stage) {
    const uint16_t mode = sor1_r16(MODE), stage = sor1_r16(STAGE);
    /* The word that the hidden line of the options sets; the opening has cleared it. */
    if (mode == MENU && s_mode != MENU && s_mode != OPTIONS && start_stage >= 2u && start_stage <= 8u) {
        sor1_w16(STAGE, start_stage - 1u);
    }
    const bool moved = mode != s_mode; /* the ten rows cost too much to look at on every tick */
    s_mode = mode;
    if (mode == PLAY && sor1_r8(DEMO) == 0u && stage < 8u) {
        for (uint32_t p = 0; p < 2u; p++) {
            const uint8_t who = sor1_r8(WHO + p);
            if ((sor1_r8(PLAYING) >> p & 1u) == 0u || who >= 3u || save->highest_stage[edition][who] > stage) continue;
            save->highest_stage[edition][who] = (uint8_t)(stage + 1u);
            s_changed = true;
        }
    }
    return moved && mode != PLAY && mode != BONUS && sor1_user_changed(save, edition);
}
