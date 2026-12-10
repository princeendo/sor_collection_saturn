/*
 * SoR2's part of SOR_COLL_01 (M2.3-user, §6.3): its best players table
 * ($FFFD30, ten rows of 16 bytes) kept verbatim per edition, and the
 * highest stage each character has reached. The platform calls these
 * between frames; the game's code is unchanged.
 */
#include "sor2_game.h"
#include "sor2_sat.h"

enum {
    TABLE = 0xFFFFFD30u,
    MODE_FLAGS = 0xFFFFFC02u, /* word: the main loop's mode ($7C bits index the table) */
    MODE_TABLE = 0x00118Cu,
    STAGE_FRAME = 0x00762Cu,  /* the stage frame's handler (the demo has its own) */
    DUEL_FRAME = 0x01010Eu,
    STAGE = 0xFFFFFC42u,      /* word: the stage in twos; $10 the ending */
    STAGE_ENDING = 0x10u,
    OBJ_STATE = 0x00u,        /* word: 1..$31 in play */
    OBJ_KIND = 0x0Cu,         /* word: the character, 0-6 in twos */
    IN_PLAY_LIMIT = 0x32u,
};

static uint32_t mode_handler(void) {
    return sor2_be32(sor2_data(MODE_TABLE + (sor2_r16(MODE_FLAGS) & 0x7Cu), 4u));
}

bool sor2_save_in_play(void) {
    const uint32_t h = mode_handler();
    return h == STAGE_FRAME || h == DUEL_FRAME;
}

void sor2_save_rows_in(const uint8_t rows[SAT_SAVE_SOR2_ROWS]) {
    uint8_t any = 0u;
    for (uint32_t i = 0; i < SAT_SAVE_SOR2_ROWS; i++) any |= rows[i];
    if (any == 0u) return; /* nothing saved yet: the cartridge's table stays */
    for (uint32_t i = 0; i < SAT_SAVE_SOR2_ROWS; i++) sor2_w8(TABLE + i, rows[i]);
}

bool sor2_save_rows_out(uint8_t rows[SAT_SAVE_SOR2_ROWS]) {
    bool changed = false;
    for (uint32_t i = 0; i < SAT_SAVE_SOR2_ROWS; i++) {
        const uint8_t v = sor2_r8(TABLE + i);
        changed |= v != rows[i];
        rows[i] = v;
    }
    return changed;
}

bool sor2_save_track_stage(uint8_t highest[8]) {
    if (mode_handler() != STAGE_FRAME) return false;
    const uint16_t stage = sor2_r16(STAGE);
    if (stage >= STAGE_ENDING) return false;
    const uint8_t n = (uint8_t)(stage / 2u + 1u);
    static const uint32_t k_players[2] = { 0xFFFFEF00u, 0xFFFFF000u };
    bool changed = false;
    for (unsigned p = 0; p < 2u; p++) {
        const uint16_t state = sor2_r16(k_players[p] + OBJ_STATE);
        const uint16_t who = sor2_r16(k_players[p] + OBJ_KIND) / 2u;
        if (state == 0u || state >= IN_PLAY_LIMIT || who >= 4u || highest[who] >= n) continue;
        highest[who] = n;
        changed = true;
    }
    return changed;
}
