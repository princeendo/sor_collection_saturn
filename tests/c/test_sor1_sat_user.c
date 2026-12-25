/* sor1_sat_user.c (M3.3-user): the back attack under each control option against the game's own
 * button routine; Resume for the player who plays; the best scores to the save and back; the
 * highest stage; the start stage; and no write in play. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAT_PAD_HOST
#include "../../src/common/sat_pad.c"
#include "../../src/sor1/saturn/sor1_sat_user.c"

const uint8_t *sor1_data(uint32_t addr, uint32_t len) { /* sor1_b05.c's other routines read the cartridge */
    printf("$%06X, %u bytes\n", (unsigned)addr, (unsigned)len);
    abort();
}

/* Not reached here; the name entry's cells (sor1_b65.c). */
void sor1_gravity(uint32_t object) { (void)object, abort(); }
void sor1_panel_cells_off_1(void) {}
void sor1_panel_cells_off_2(void) {}
void sor1_panel_name(uint32_t player) { (void)player; }
void sor1_panel_letter(uint32_t player) { (void)player; }

/* The game's own numbers, not the tested file's. */
_Static_assert(MODE == 0xFFFF00 && STAGE == 0xFFFF02 && PLAYING == 0xFFFF18 && WHO == 0xFFFF1E && DEMO == 0xFFFF2A, "work RAM");
_Static_assert(MENU == 0x10 && OPTIONS == 0x12 && PLAY == 0x16 && BONUS == 0x1A, "modes");

enum { P1 = 0xFFB800, P1_PAD = 0xFFFC04 };
static const uint8_t k_map[8] = { SAT_MAP_A, SAT_MAP_B, SAT_MAP_C, SAT_MAP_NONE, SAT_MAP_A, SAT_MAP_NONE, SAT_MAP_BACK,
                                  SAT_MAP_NONE };

/* The B, C and A bits ($10, $20, $40) that the player's object gets. */
static uint8_t in_play(uint16_t option, uint16_t raw, uint8_t profile) {
    sor1_w16(BUTTONS, option);
    const uint16_t a = sor1_user_actions(raw, profile, k_map);
    const uint8_t pad = (uint8_t)((a & SAT_ACT_A ? 0x40u : 0u) | (a & SAT_ACT_B ? 0x10u : 0u) | (a & SAT_ACT_C ? 0x20u : 0u));
    sor1_w16(P1_PAD, (uint16_t)(pad << 8 | pad));
    sor1_w16(P1 + 0x54u, 0u);
    sor1_player_buttons(P1);
    return sor1_r8(P1 + 0x54u) & 0x70u;
}

static void controls(void) {
    for (uint16_t option = 0; option < 3u; option++) {
        assert(in_play(option, SAT_BTN_X, SAT_PAD_PROFILE_QOL) == 0x30u);
        assert(in_play(option, SAT_BTN_L, SAT_PAD_PROFILE_CUSTOM) == 0x30u);
        assert(in_play(option, SAT_BTN_X, SAT_PAD_PROFILE_CLASSIC) == 0u);
        assert(in_play(option, SAT_BTN_Y, SAT_PAD_PROFILE_CUSTOM) == in_play(option, SAT_BTN_A, SAT_PAD_PROFILE_CLASSIC));
    }
    for (uint32_t raw = 0; raw < 0x10000u; raw += 8u) { /* every other press is sat_pad.c's */
        sor1_w16(BUTTONS, 0u);
        assert(sor1_user_actions((uint16_t)raw, 0u, k_map) == sat_pad_map((uint16_t)raw, 0u, k_map));
        sor1_w16(BUTTONS, 2u);
        assert(sor1_user_actions((uint16_t)raw, 1u, k_map) == sat_pad_map((uint16_t)raw, 1u, k_map));
        for (uint16_t option = 1u; option < 3u; option++) { /* X among the others */
            const uint16_t rest = sat_pad_map((uint16_t)(raw & ~(uint32_t)SAT_BTN_X), SAT_PAD_PROFILE_QOL, k_map);
            const uint16_t back = (raw & SAT_BTN_X) == 0u ? 0u : option == 1u ? SAT_ACT_A | SAT_ACT_B : SAT_ACT_A | SAT_ACT_C;
            sor1_w16(BUTTONS, option);
            assert(sor1_user_actions((uint16_t)raw, SAT_PAD_PROFILE_QOL, k_map) == (rest | back));
        }
    }
    sor1_w16(BUTTONS, 0u);
}

static void resume(void) {
    sor1_w8(0xFFFA46u, 0u);
    assert(!sor1_user_paused());
    sor1_w8(0xFFFA46u, 1u);
    assert(sor1_user_paused());
    sor1_w8(0xFFFA46u, 0u);
    for (uint8_t playing = 1u; playing <= 3u; playing++) {
        uint16_t a[2] = { SAT_ACT_START, 0u };
        sor1_w8(PLAYING, playing);
        sor1_user_resume(a);
        assert(a[playing == 2u] == SAT_ACT_START && a[playing != 2u] == 0u);
    }
}

static void row(uint32_t r, uint32_t bcd, uint8_t stage, const uint8_t name[3], uint8_t level) {
    const uint32_t at = TABLE + r * ROW;
    sor1_w32(at, bcd);
    sor1_w16(at + 4u, stage);
    sor1_w8(at + 6u, 0u);
    for (uint32_t i = 0; i < 3u; i++) sor1_w8(at + 7u + i, name[i]);
    sor1_w16(at + 10u, level);
}

static void cartridge_rows(void) {
    static const uint8_t k_aaa[3] = { 1, 1, 1 };
    for (uint32_t r = 0; r < 10u; r++) row(r, r == 0u ? 0x100000u : (10u - r) << 16, 1u, k_aaa, 1u);
}

static void scores(void) {
    static sat_save_t save, other;
    uint8_t table[120], good[120];
    cartridge_rows();
    sor1_user_start(&save, ED_SOR1_JP); /* nothing saved: the cartridge's stay */
    assert(sor1_r32(TABLE) == 0x100000u && save.scores[ED_SOR1_JP][0].score == 100000u);
    assert(save.scores[ED_SOR1_JP][9].score == 10000u && memcmp(save.scores[ED_SOR1_JP][9].initials, "AAA\x11", 4u) == 0);
    assert(!sor1_user_changed(&save, ED_SOR1_JP));
    static const uint8_t k_name[3] = { 26, 0x1B, 0 };
    row(0, 0x80000000u | 0x39999999u, 8u, k_name, 3u); /* player 1's mark, the end sign */
    assert(sor1_user_changed(&save, ED_SOR1_JP) && !sor1_user_changed(&save, ED_SOR1_JP));
    assert(save.scores[ED_SOR1_JP][0].score == 39999999u && memcmp(save.scores[ED_SOR1_JP][0].initials, "Z  \x83", 4u) == 0);
    sor1_w32(TABLE, 0x39999998u);
    assert(sor1_user_changed(&save, ED_SOR1_JP));
    sor1_w32(TABLE, 0x39999999u);
    assert(sor1_user_changed(&save, ED_SOR1_JP));
    row(0, 0x39999999u, 8u, (const uint8_t[3]){ 26, 0, 0 }, 3u); /* as the score screen leaves it */
    assert(!sor1_user_changed(&save, ED_SOR1_JP));
    static const struct { uint8_t at, value; } k_same_score[] = { { 5, 7 }, { 7, 25 }, { 8, 2 }, { 9, 2 }, { 11, 2 } };
    for (uint32_t i = 0; i < 5u; i++) { /* the stage, a letter or the level alone is a change too */
        sor1_w8(TABLE + k_same_score[i].at, k_same_score[i].value);
        assert(sor1_user_changed(&save, ED_SOR1_JP) && !sor1_user_changed(&save, ED_SOR1_JP));
    }
    for (uint32_t i = 0; i < 120u; i++) good[i] = sor1_r8(TABLE + i);
    cartridge_rows();
    sor1_user_start(&save, ED_SOR1_JP);
    for (uint32_t i = 0; i < 120u; i++) table[i] = sor1_r8(TABLE + i);
    assert(memcmp(table, good, 120u) == 0);

    sor1_w8(TABLE, 0x40u | 0x39u); /* player 2's mark is no part of the score */
    assert(!sor1_user_changed(&save, ED_SOR1_JP) && save.scores[ED_SOR1_JP][0].score == 39999999u);

    static const struct { uint8_t at, value; } k_bad[] = {
        { 0, 'a' }, { 1, 0 }, { 2, '[' }, { 0, '@' }, { 3, 0x01 }, { 3, 0x91 }, { 3, 0xE1 }, { 3, 0x14 }, { 4, 0 },
    };
    for (uint32_t i = 0; i < sizeof k_bad / sizeof k_bad[0]; i++) { /* the first of ten rows is bad: the cartridge's is there, in its order */
        for (uint32_t r = 0; r < 10u; r++) other.scores[0][r] = (sat_save_score_t){ 700000u - r, { 'A', 'Z', ' ', 0x10 } };
        if (k_bad[i].at < 4u) other.scores[0][0].initials[k_bad[i].at] = k_bad[i].value;
        else other.scores[0][0].score = 40000000u;
        other.scores[1][0] = other.scores[0][1]; /* the next edition's first row is not an eleventh */
        cartridge_rows();
        sor1_user_start(&other, ED_SOR1_USA);
        assert(sor1_r32(TABLE + 10u * ROW) == 0u);
        for (uint32_t r = 0; r < 9u; r++) assert(other.scores[0][r].score == 699999u - r);
        assert(sor1_r32(TABLE) == 0x699999u && sor1_r32(TABLE + 9u * ROW) == 0x100000u);
        assert(other.scores[0][9].score == 100000u && memcmp(other.scores[0][9].initials, "AAA\x11", 4u) == 0);
    }
    /* the other games' and editions' parts are never touched */
    static sat_save_t zero;
    assert(memcmp(save.sor2_rows, zero.sor2_rows, sizeof save.sor2_rows) == 0);
    assert(memcmp(save.scores[0], zero.scores[0], sizeof save.scores[0]) == 0);
    assert(memcmp(save.scores[2], zero.scores[2], 6u * sizeof save.scores[0]) == 0);
}

/* Every row that the game itself can make, through its own name entry, comes back from a save as it was. */
static void every_row(void) {
    static sat_save_t save;
    static const uint8_t k_letter[] = { 0u, 1u, 25u, 26u }; /* A, B, Z, the end sign */
    for (uint32_t i = 0; i < 9u * 4u * 2u * 64u; i++) {
        const uint32_t stage = i % 9u, level = i / 9u % 4u, player = i / 36u % 2u, keys = i / 72u;
        const uint32_t object = player == 0u ? 0xFFB800u : 0xFFB880u, score = player == 0u ? 0xFFFF08u : 0xFFFF10u;
        memset(g_wram, 0, sizeof g_wram);
        cartridge_rows();
        save = (sat_save_t){ 0 };
        sor1_user_start(&save, ED_SOR1_USA);
        sor1_w16(0xFFFF02u, stage == 8u ? 0xFEu : (uint16_t)stage); /* $FE: after the last stage (sor1_b56.c) */
        sor1_w16(0xFFFFC6u, (uint16_t)level);
        sor1_w16(MODE, 0x1Au);
        sor1_w32(score, 0x555300u);
        sor1_name_entry(object);
        for (uint32_t n = 0; n < 3u && sor1_r8(object + 0x30u) == 1u; n++) {
            sor1_w16(object + 0x62u, k_letter[keys >> n * 2u & 3u]);
            sor1_w8(object + 0x55u, 0x40u);
            sor1_name_entry(object);
        }
        assert(sor1_r8(object + 0x30u) == 2u && (sor1_r32(TABLE) & 0x3FFFFFFFu) == 0x555300u);
        assert(sor1_r16(TABLE + 4u) == (stage == 8u ? 0xFFu : stage + 1u));
        assert(sor1_user_changed(&save, ED_SOR1_USA));
        uint8_t table[120];
        sor1_w8(TABLE, sor1_r8(TABLE) & 0x3Fu); /* the score screen clears the mark and the end sign */
        for (uint32_t c = 7u; c < 10u; c++) if (sor1_r8(TABLE + c) == 0x1Bu) sor1_w8(TABLE + c, 0u);
        for (uint32_t b = 0; b < 120u; b++) table[b] = sor1_r8(TABLE + b);
        memset(g_wram, 0, sizeof g_wram); /* the next boot */
        cartridge_rows();
        sor1_user_start(&save, ED_SOR1_USA);
        for (uint32_t b = 0; b < 120u; b++) assert(sor1_r8(TABLE + b) == table[b]);
    }
}

static void stages(uint8_t edition) {
    static sat_save_t save, before;
    memset(&save, 8, sizeof save); /* every other part has Stage 8, which must neither hold this one back nor change */
    memset(save.scores[edition], 0, sizeof save.scores[0]);
    memset(save.highest_stage[edition], 0, sizeof save.highest_stage[0]);
    memset(g_wram, 0, sizeof g_wram);
    cartridge_rows();
    before = save;
    sor1_user_start(&save, edition);
    const uint8_t *const high = save.highest_stage[edition];
    sor1_w16(MODE, PLAY);
    sor1_w16(STAGE, 3u);
    sor1_w8(WHO, 2u);
    sor1_w8(PLAYING, 1u);
    sor1_w8(DEMO, 1u);
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 0u); /* the demonstration */
    sor1_w8(DEMO, 0x81u); /* and its end by a Start */
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 0u);
    sor1_w8(DEMO, 0u);
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 4u && high[0] == 0u); /* not written in play */
    sor1_w16(STAGE, 0xFEu);
    sor1_w8(PLAYING, 3u);
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 4u && high[0] == 0u);
    sor1_w16(STAGE, 0u);
    sor1_w8(WHO - 1u, 1u); /* not player 2's byte */
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 4u && high[0] == 1u && high[1] == 0u); /* Stage 1 counts, and 4 stays 4 */
    sor1_w16(STAGE, 8u); /* no such stage */
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 4u && high[0] == 1u);
    sor1_w16(STAGE, 7u);
    assert(!sor1_user_frame(&save, edition, 0u) && high[2] == 8u && high[0] == 8u);
    sor1_w8(WHO, 3u); /* no character: the next byte is not his */
    assert(!sor1_user_frame(&save, edition, 0u) && high[3] == 0u);
    sor1_w16(MODE, BONUS);
    assert(!sor1_user_frame(&save, edition, 0u));
    sor1_w16(MODE, 0x18u);
    assert(sor1_user_frame(&save, edition, 0u) && !sor1_user_frame(&save, edition, 0u)); /* once */
    sor1_w16(MODE, 0x1Cu);
    assert(!sor1_user_frame(&save, edition, 0u)); /* nothing new at the next change of mode */
    sor1_w32(TABLE, 0x00200000u); /* a new score is seen at the next change of mode */
    assert(!sor1_user_frame(&save, edition, 0u));
    sor1_w16(MODE, 0x0Cu);
    assert(sor1_user_frame(&save, edition, 0u) && save.scores[edition][0].score == 200000u);
    sor1_w32(TABLE, 0x00300000u);
    sor1_w16(MODE, PLAY); /* nor on the way into play */
    assert(!sor1_user_frame(&save, edition, 0u) && save.scores[edition][0].score == 200000u);

    for (uint8_t playing = 0u; playing < 4u; playing++) { /* each player's own character, and only who plays */
        memset(save.highest_stage[edition], 0, 3u);
        sor1_w16(STAGE, 4u);
        sor1_w8(PLAYING, playing);
        sor1_w8(WHO, 1u);
        sor1_w8(WHO + 1u, 2u);
        assert(!sor1_user_frame(&save, edition, 0u));
        assert(high[0] == 0u && high[1] == (playing & 1u ? 5u : 0u) && high[2] == (playing & 2u ? 5u : 0u));
    }
    sor1_w32(TABLE, 0x00400000u); /* a new stage and a new score in one save */
    sor1_w16(MODE, 0x18u);
    assert(sor1_user_frame(&save, edition, 0u) && save.scores[edition][0].score == 400000u);

    /* the start stage: at the menu, but not on the way back from the options */
    static const struct { uint16_t before; uint8_t start; uint16_t want; } k_start[] = {
        { 0x0Au, 5u, 4u }, { 0x0Au, 2u, 1u }, { 0x0Au, 8u, 7u }, { OPTIONS, 5u, 3u }, { MENU, 5u, 3u },
        { 0x0Au, 0u, 3u }, { 0x0Au, 1u, 3u }, { 0x0Au, 9u, 3u },
    };
    for (uint32_t i = 0; i < sizeof k_start / sizeof k_start[0]; i++) {
        sor1_w16(MODE, k_start[i].before);
        (void)sor1_user_frame(&save, edition, 0u);
        sor1_w16(STAGE, 3u);
        sor1_w16(MODE, MENU);
        (void)sor1_user_frame(&save, edition, k_start[i].start);
        assert(sor1_r16(STAGE) == k_start[i].want);
    }
    memcpy(before.scores[edition], save.scores[edition], sizeof save.scores[0]);
    memcpy(before.highest_stage[edition], save.highest_stage[edition], sizeof save.highest_stage[0]);
    assert(memcmp(&save, &before, sizeof save) == 0);
}

int main(void) {
    controls();
    resume();
    scores();
    every_row();
    stages(ED_SOR1_USA);
    stages(ED_SOR1_JP);
    printf("sor1_sat_user OK\n");
    return 0;
}
