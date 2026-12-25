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
    }
    sor1_w16(BUTTONS, 0u);
}

static void resume(void) {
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
    for (uint32_t i = 0; i < 120u; i++) good[i] = sor1_r8(TABLE + i);
    cartridge_rows();
    sor1_user_start(&save, ED_SOR1_JP);
    for (uint32_t i = 0; i < 120u; i++) table[i] = sor1_r8(TABLE + i);
    assert(memcmp(table, good, 120u) == 0);

    static const struct { uint8_t at, value; } k_bad[] = { { 0, 'a' }, { 1, 0 }, { 2, '[' }, { 3, 0x01 }, { 3, 0x91 }, { 3, 0x14 } };
    for (uint32_t i = 0; i < sizeof k_bad / sizeof k_bad[0]; i++) { /* one bad row: none is taken */
        other = save;
        memcpy(other.scores[0], save.scores[ED_SOR1_JP], sizeof other.scores[0]);
        other.scores[0][5].initials[k_bad[i].at] = k_bad[i].value;
        cartridge_rows();
        sor1_user_start(&other, ED_SOR1_USA);
        assert(sor1_r32(TABLE) == 0x100000u && other.scores[0][5].score == 50000u);
    }
    other = save;
    other.scores[ED_SOR1_JP][9].score = 40000000u;
    cartridge_rows();
    sor1_user_start(&other, ED_SOR1_JP);
    assert(sor1_r32(TABLE) == 0x100000u);
    /* the other games' and editions' parts are never touched */
    static sat_save_t zero;
    assert(memcmp(save.sor2_rows, zero.sor2_rows, sizeof save.sor2_rows) == 0);
    assert(memcmp(save.scores[0], zero.scores[0], sizeof save.scores[0]) == 0);
    assert(memcmp(save.scores[2], zero.scores[2], 6u * sizeof save.scores[0]) == 0);
}

static void stages(void) {
    static sat_save_t save;
    memset(g_wram, 0, sizeof g_wram);
    cartridge_rows();
    sor1_user_start(&save, ED_SOR1_USA);
    const uint8_t *const high = save.highest_stage[ED_SOR1_USA];
    sor1_w16(MODE, PLAY);
    sor1_w16(STAGE, 3u);
    sor1_w8(WHO, 2u);
    sor1_w8(PLAYING, 1u);
    sor1_w8(DEMO, 1u);
    assert(!sor1_user_frame(&save, 0u, 0u) && high[2] == 0u); /* the demonstration */
    sor1_w8(DEMO, 0u);
    assert(!sor1_user_frame(&save, 0u, 0u) && high[2] == 4u && high[0] == 0u); /* not written in play */
    sor1_w16(STAGE, 0xFEu);
    sor1_w8(PLAYING, 3u);
    assert(!sor1_user_frame(&save, 0u, 0u) && high[2] == 4u && high[0] == 0u);
    sor1_w16(STAGE, 1u);
    assert(!sor1_user_frame(&save, 0u, 0u) && high[2] == 4u && high[0] == 2u);
    sor1_w16(MODE, BONUS);
    assert(!sor1_user_frame(&save, 0u, 0u));
    sor1_w16(MODE, 0x18u);
    assert(sor1_user_frame(&save, 0u, 0u) && !sor1_user_frame(&save, 0u, 0u)); /* once */
    sor1_w32(TABLE, 0x00200000u); /* a new score is seen at the next change of mode */
    assert(!sor1_user_frame(&save, 0u, 0u));
    sor1_w16(MODE, 0x0Cu);
    assert(sor1_user_frame(&save, 0u, 0u) && save.scores[ED_SOR1_USA][0].score == 200000u);

    /* the start stage: at the menu, but not on the way back from the options */
    static const struct { uint16_t before; uint8_t start; uint16_t want; } k_start[] = {
        { 0x0Au, 5u, 4u }, { OPTIONS, 5u, 1u }, { MENU, 5u, 1u }, { 0x0Au, 0u, 1u }, { 0x0Au, 9u, 1u },
    };
    for (uint32_t i = 0; i < sizeof k_start / sizeof k_start[0]; i++) {
        sor1_w16(MODE, k_start[i].before);
        (void)sor1_user_frame(&save, 0u, 0u);
        sor1_w16(STAGE, 1u);
        sor1_w16(MODE, MENU);
        (void)sor1_user_frame(&save, 0u, k_start[i].start);
        assert(sor1_r16(STAGE) == k_start[i].want);
    }
}

int main(void) {
    controls();
    resume();
    scores();
    stages();
    printf("sor1_sat_user OK\n");
    return 0;
}
