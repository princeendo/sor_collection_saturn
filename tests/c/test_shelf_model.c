/* The shelf's menus (M1.2, src/launcher/shelf_model.c): what can be launched,
 * the card's options, the button remap, the handoff and the save.
 * With a MANIFEST.BIN as argument: print the editions it marks playable. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sat_crc32.h"
#include "sat_pad.h"
#include "shelf_model.h"

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)
#define BIT(e) (1u << (e))

static shelf_t s;
static sat_save_t save;

static uint8_t press(uint16_t buttons) { return shelf_step(&s, &save, buttons); }

static const char *
value(unsigned row)
{
    static char out[20];
    shelf_row_value(&s, &save, row, out);
    return out;
}

static void
start(uint8_t playable, uint8_t cursor)
{
    sat_save_defaults(&save);
    shelf_init(&s, &save, playable, cursor);
}

static void
to_row(unsigned row)
{
    for (unsigned i = 0; i < SHELF_ROW_COUNT && s.row != row; i++) {
        CHECK(press(SAT_BTN_DOWN) == SHELF_NONE);
    }
    CHECK(s.row == row);
}

static void
test_only_playable_editions(void)
{
    /* Nothing playable: no box opens and no press launches. */
    start(0u, 0u);
    for (unsigned g = 0; g < SHELF_GAMES; g++) {
        CHECK(s.edition[g] == SHELF_NONE);
        CHECK(shelf_cover(&s, g) == (g == 0u ? ED_SOR1_USA : g == 1u ? ED_SOR2_USA : ED_SOR3_USA));
        CHECK(press(SAT_BTN_START) == SHELF_NONE && press(SAT_BTN_A) == SHELF_NONE);
        CHECK(s.screen == SHELF_BOXES && s.message != NULL);
        (void)press(SAT_BTN_RIGHT);
        CHECK(s.message == NULL);
    }
    /* Only the JP/EU cartridge: Europe and Japan, never the USA edition. */
    start(BIT(ED_SOR2_JP) | BIT(ED_SOR2_EU), 1u);
    CHECK(s.edition[0] == SHELF_NONE && s.edition[2] == SHELF_NONE && s.edition[1] == ED_SOR2_JP);
    (void)press(SAT_BTN_A);
    CHECK(s.screen == SHELF_CARD);
    to_row(SHELF_ROW_EDITION);
    for (unsigned i = 0; i < 6u; i++) {
        (void)press(i < 3u ? SAT_BTN_RIGHT : SAT_BTN_LEFT);
        CHECK(s.edition[1] == ED_SOR2_JP || s.edition[1] == ED_SOR2_EU);
        CHECK(s.edition[1] == (i % 2u == 0u ? ED_SOR2_EU : ED_SOR2_JP));
    }
    /* One edition: the row stays where it is. */
    start(BIT(ED_SOR3_EU), 2u);
    (void)press(SAT_BTN_A);
    to_row(SHELF_ROW_EDITION);
    (void)press(SAT_BTN_RIGHT);
    CHECK(s.edition[2] == ED_SOR3_EU);
    CHECK(shelf_row_shown(&s, SHELF_ROW_TIMING) && strcmp(value(SHELF_ROW_TIMING), "50 HZ") == 0);
    /* The last edition comes back, unless this disc does not have it. */
    save.last_edition[1] = ED_SOR2_EU;
    shelf_init(&s, &save, 0xFFu, 7u);
    CHECK(s.edition[1] == ED_SOR2_EU && s.cursor == 0u);
    shelf_init(&s, &save, BIT(ED_SOR2_USA), 0u);
    CHECK(s.edition[1] == ED_SOR2_USA);
    save.last_edition[1] = ED_SOR3_USA; /* another game's */
    shelf_init(&s, &save, 0xFFu, 0u);
    CHECK(s.edition[1] == ED_SOR2_USA);
}

static void
test_launch_and_defaults(void)
{
    boot_handoff_t h;
    start(0xFFu, 1u);
    CHECK(press(SAT_BTN_A) == SHELF_NONE);
    CHECK(press(SAT_BTN_B) == SHELF_NONE && s.screen == SHELF_BOXES);
    (void)press(SAT_BTN_C);
    CHECK(press(SAT_BTN_C) == ED_SOR2_USA); /* START GAME is the first row */
    to_row(SHELF_ROW_AUDIO);
    CHECK(press(SAT_BTN_START) == ED_SOR2_USA);
    for (uint8_t e = 0; e < SAT_EDITIONS; e++) {
        memset(&h, 0xEE, sizeof(h));
        shelf_handoff(&save, e, &h);
        CHECK(h.edition_id == e && h.audio_mode == 0u && h.sprite_mode == 0u && h.start_stage == 0u);
        CHECK(h.video_hz == (e == ED_SOR3_EU)); /* Q-002 (d) */
        CHECK(h.last_shelf_cursor == shelf_game_of(e));
        CHECK(h.pad_profile[0] == SAT_PAD_PROFILE_QOL && h.pad_profile[1] == SAT_PAD_PROFILE_QOL);
        CHECK(h.target == 0xEEu && h.extram_mb == 0xEEu && h.bins[1].fad == 0xEEEEEEEEu); /* the caller's */
    }
}

static void
test_options_reach_the_handoff_and_the_save(void)
{
    boot_handoff_t h;
    start(0xFFu, 1u);
    save.highest_stage[ED_SOR2_EU][3] = 4u;
    save.highest_stage[ED_SOR2_EU][0] = 2u;
    save.highest_stage[ED_SOR2_USA][0] = 8u;
    (void)press(SAT_BTN_A);
    CHECK(!shelf_row_shown(&s, SHELF_ROW_TIMING));
    to_row(SHELF_ROW_EDITION);
    (void)press(SAT_BTN_LEFT);
    CHECK(s.edition[1] == ED_SOR2_EU && strcmp(value(SHELF_ROW_EDITION), "EUROPE") == 0);
    CHECK(shelf_row_shown(&s, SHELF_ROW_TIMING));
    to_row(SHELF_ROW_STAGE);
    CHECK(strcmp(value(SHELF_ROW_STAGE), "TITLE") == 0);
    for (unsigned n = 1; n <= 4u; n++) {
        (void)press(SAT_BTN_RIGHT);
        CHECK(save.start_stage[ED_SOR2_EU] == n);
    }
    (void)press(SAT_BTN_RIGHT); /* 4 is the furthest: round to the title */
    CHECK(save.start_stage[ED_SOR2_EU] == 0u);
    (void)press(SAT_BTN_LEFT);
    CHECK(strcmp(value(SHELF_ROW_STAGE), "STAGE 4") == 0);
    to_row(SHELF_ROW_AUDIO);
    (void)press(SAT_BTN_RIGHT);
    to_row(SHELF_ROW_DISPLAY);
    (void)press(SAT_BTN_LEFT);
    to_row(SHELF_ROW_TIMING);
    CHECK(strcmp(value(SHELF_ROW_TIMING), "60 HZ") == 0);
    (void)press(SAT_BTN_A);
    CHECK(strcmp(value(SHELF_ROW_TIMING), "50 HZ") == 0);
    to_row(SHELF_ROW_PORT2);
    (void)press(SAT_BTN_RIGHT);
    CHECK(press(SAT_BTN_START) == ED_SOR2_EU);
    memset(&h, 0, sizeof(h));
    shelf_handoff(&save, ED_SOR2_EU, &h);
    CHECK(h.audio_mode == 1u && h.sprite_mode == 1u && h.video_hz == 1u && h.start_stage == 4u);
    CHECK(h.pad_profile[0] == SAT_PAD_PROFILE_QOL && h.pad_profile[1] == SAT_PAD_PROFILE_CLASSIC);
    /* The other editions keep their own stage and timing, the other games their pads. */
    shelf_handoff(&save, ED_SOR2_USA, &h);
    CHECK(h.video_hz == 0u && h.start_stage == 0u);
    shelf_handoff(&save, ED_SOR3_EU, &h);
    CHECK(h.video_hz == 1u && h.pad_profile[1] == SAT_PAD_PROFILE_QOL);
    /* A stored stage past the furthest one is cut. */
    save.start_stage[ED_SOR2_EU] = 7u;
    shelf_handoff(&save, ED_SOR2_EU, &h);
    CHECK(h.start_stage == 4u);
    /* The whole choice survives Backup RAM. */
    save.crc32 = sat_crc32(&save, offsetof(sat_save_t, crc32));
    sat_save_t back;
    CHECK(sat_save_from_record(&back, &save) == 0 && memcmp(&back, &save, sizeof(back)) == 0);
}

static void
test_remap(void)
{
    static const uint16_t row[8] = { SAT_BTN_L, SAT_BTN_A, SAT_BTN_B, SAT_BTN_R, SAT_BTN_X, SAT_BTN_Y, 0u, 0u };
    boot_handoff_t h;
    bool optional;
    start(0xFFu, 1u);
    (void)press(SAT_BTN_A);
    to_row(SHELF_ROW_PORT2);
    (void)press(SAT_BTN_A);
    CHECK(s.screen == SHELF_REMAP && s.remap_port == 1u);
    CHECK(strcmp(shelf_remap_action(&s, &optional), "ATTACK (B)") == 0 && !optional);
    (void)press(SAT_BTN_START); /* attack needs a button */
    CHECK(s.remap_at == 0u);
    for (unsigned i = 0; i < 8u; i++) {
        CHECK(s.screen == SHELF_REMAP && s.remap_at == i);
        (void)press(row[i] != 0u ? row[i] : SAT_BTN_START);
        if (i == 0u) {
            (void)press(SAT_BTN_L); /* taken */
            CHECK(s.remap_at == 1u && s.message != NULL);
        }
    }
    CHECK(s.screen == SHELF_CARD && save.pad_profile[1][1] == SAT_PAD_PROFILE_CUSTOM);
    shelf_handoff(&save, ED_SOR2_USA, &h);
    CHECK(h.pad_profile[0] == SAT_PAD_PROFILE_QOL && h.pad_profile[1] == SAT_PAD_PROFILE_CUSTOM);
    const uint8_t *const map = h.btn_map[1];
    CHECK(sat_pad_map(SAT_BTN_L, h.pad_profile[1], map) == SAT_ACT_B);
    CHECK(sat_pad_map(SAT_BTN_A, h.pad_profile[1], map) == SAT_ACT_C);
    CHECK(sat_pad_map(SAT_BTN_B, h.pad_profile[1], map) == SAT_ACT_A);
    CHECK(sat_pad_map(SAT_BTN_R, h.pad_profile[1], map) == (SAT_ACT_B | SAT_ACT_C));
    CHECK(sat_pad_map(SAT_BTN_X, h.pad_profile[1], map) == SAT_ACT_X);
    CHECK(sat_pad_map(SAT_BTN_C | SAT_BTN_Z, h.pad_profile[1], map) == 0u);
    /* Cancelled: nothing changes. */
    const sat_save_t before = save;
    to_row(SHELF_ROW_PORT1);
    (void)press(SAT_BTN_A);
    (void)press(SAT_BTN_C);
    (void)press(SAT_BTN_LEFT);
    CHECK(s.screen == SHELF_CARD && memcmp(&before, &save, sizeof(save)) == 0);
}

static void
test_tabs_and_scores(void)
{
    char line[24];
    start(0xFFu, 0u);
    (void)press(SAT_BTN_DOWN);
    for (unsigned i = 0; i < 2u; i++) {
        CHECK(press(SAT_BTN_A) == SHELF_NONE && s.screen == SHELF_TABS && s.message != NULL);
        (void)press(SAT_BTN_RIGHT);
    }
    (void)press(SAT_BTN_UP);
    CHECK(s.screen == SHELF_BOXES && s.cursor == 0u);
    CHECK(!shelf_score_line(&save, ED_SOR2_JP, 0u, line) && !shelf_score_line(&save, ED_SOR1_USA, 0u, line));
    static const uint8_t row[16] = { 0x12, 0x34, 0x50, 0x0E, 0x06, 'C', 'W', 0x01 };
    memcpy(&save.sor2_rows[1][16u * 9u], row, sizeof(row));
    CHECK(shelf_score_line(&save, ED_SOR2_JP, 9u, line) && strcmp(line, "10 123450 CW  SAMMY 8") == 0);
    CHECK(!shelf_score_line(&save, ED_SOR2_EU, 9u, line));
    save.scores[ED_SOR1_JP][0] = (sat_save_score_t){ 4294967295u, { 'A', 'B', 'C', 0 } };
    CHECK(shelf_score_line(&save, ED_SOR1_JP, 0u, line) && strcmp(line, " 1 94967295 ABC") == 0);
}

int
main(int argc, char **argv)
{
    if (argc == 2) {
        static uint8_t blob[16384];
        FILE *const f = fopen(argv[1], "rb");
        if (f == NULL) {
            return 2;
        }
        const size_t n = fread(blob, 1, sizeof(blob), f);
        fclose(f);
        printf("%u\n", shelf_playable(blob, (uint32_t)n));
        return 0;
    }
    test_only_playable_editions();
    test_launch_and_defaults();
    test_options_reach_the_handoff_and_the_save();
    test_remap();
    test_tabs_and_scores();
    if (failures == 0) {
        printf("shelf_model OK\n");
    }
    return failures != 0;
}
