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
        CHECK(s.message == NULL && s.cursor == (g + 1u) % SHELF_GAMES);
    }
    (void)press(SAT_BTN_LEFT);
    CHECK(s.cursor == 2u);
    (void)press(SAT_BTN_LEFT);
    CHECK(s.cursor == 1u);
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
    (void)press(SAT_BTN_DOWN);
    CHECK(s.row == SHELF_ROW_EDITION);
    (void)press(SAT_BTN_UP);
    CHECK(s.row == SHELF_ROW_START);
    (void)press(SAT_BTN_UP); /* round the end */
    CHECK(s.row == SHELF_ROW_SCORES);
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
    for (unsigned n = 2; n <= 4u; n++) { /* no stage 1: the title starts there */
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

/* The words on the card, tied to the values the game and the pad code read. */
static void
test_words_name_their_values(void)
{
    static const char *const names[SHELF_ROW_COUNT] = {
        [SHELF_ROW_START] = "START GAME", [SHELF_ROW_EDITION] = "EDITION", [SHELF_ROW_STAGE] = "START AT",
        [SHELF_ROW_AUDIO] = "AUDIO", [SHELF_ROW_DISPLAY] = "DISPLAY", [SHELF_ROW_TIMING] = "TIMING",
        [SHELF_ROW_PORT1] = "PORT 1", [SHELF_ROW_PORT2] = "PORT 2", [SHELF_ROW_SCORES] = "HIGH SCORES",
    };
    static const char *const profile[3] = {
        [SAT_PAD_PROFILE_QOL] = "6-BUTTON", [SAT_PAD_PROFILE_CLASSIC] = "CLASSIC", [SAT_PAD_PROFILE_CUSTOM] = "CUSTOM",
    };
    static const struct { uint8_t action; const char *name; } remap[8] = {
        { SAT_MAP_B, "ATTACK (B)" }, { SAT_MAP_C, "JUMP (C)" }, { SAT_MAP_A, "SPECIAL (A)" }, { SAT_MAP_BACK, "BACK ATTACK (B+C)" },
        { SAT_MAP_X, "X" }, { SAT_MAP_Y, "Y" }, { SAT_MAP_Z, "Z" }, { SAT_MAP_MODE, "MODE" },
    };
    static const uint16_t button[8] = { SAT_BTN_A, SAT_BTN_B, SAT_BTN_C, SAT_BTN_X, SAT_BTN_Y, SAT_BTN_Z, SAT_BTN_L, SAT_BTN_R };
    start(0xFFu, 1u);
    for (unsigned r = 0; r < SHELF_ROW_COUNT; r++) {
        CHECK(strcmp(shelf_row_name(r), names[r]) == 0);
    }
    for (unsigned v = 0; v < 2u; v++) {
        save.audio_mode = (uint8_t)v;
        save.sprite_mode = (uint8_t)v;
        CHECK(strcmp(value(SHELF_ROW_AUDIO), v == 0u ? "STREAMED" : "SYNTH") == 0);
        CHECK(strcmp(value(SHELF_ROW_DISPLAY), v == 0u ? "SMOOTH" : "ORIGINAL") == 0);
    }
    for (unsigned v = 0; v < 9u; v++) {
        save.pad_profile[1][0] = (uint8_t)(v % 3u);
        save.pad_profile[1][1] = (uint8_t)(v / 3u);
        CHECK(strcmp(value(SHELF_ROW_PORT1), profile[v % 3u]) == 0 && strcmp(value(SHELF_ROW_PORT2), profile[v / 3u]) == 0);
    }
    (void)press(SAT_BTN_A);
    to_row(SHELF_ROW_PORT1);
    (void)press(SAT_BTN_A);
    for (unsigned i = 0; i < 8u; i++) {
        bool optional = false;
        CHECK(s.screen == SHELF_REMAP && strcmp(shelf_remap_action(&s, &optional), remap[i].name) == 0);
        CHECK(optional == (i >= 3u)); /* attack, jump and special need a button */
        if (!optional) {
            (void)press(SAT_BTN_START);
            CHECK(s.screen == SHELF_REMAP && s.remap_at == i);
        }
        (void)press(button[i]); /* btn_map's order (sat_pad.h) */
    }
    for (unsigned i = 0; i < 8u; i++) {
        CHECK(save.btn_map[1][0][i] == remap[i].action);
    }
}

/* Every edition: its game, title, region, and only its own pads and scores on the card. */
static void
test_each_edition_shows_its_own(void)
{
    static const struct { uint8_t edition; uint8_t game; const char *title; const char *region; } all[SAT_EDITIONS] = {
        { ED_SOR1_USA, 0u, "STREETS OF RAGE", "USA" }, { ED_SOR1_JP, 0u, "BARE KNUCKLE", "JAPAN" },
        { ED_SOR2_USA, 1u, "STREETS OF RAGE 2", "USA" }, { ED_SOR2_JP, 1u, "BARE KNUCKLE II", "JAPAN" },
        { ED_SOR2_EU, 1u, "STREETS OF RAGE 2", "EUROPE" }, { ED_SOR3_USA, 2u, "STREETS OF RAGE 3", "USA" },
        { ED_SOR3_JP, 2u, "BARE KNUCKLE III", "JAPAN" }, { ED_SOR3_EU, 2u, "STREETS OF RAGE 3", "EUROPE" },
    };
    for (unsigned i = 0; i < SAT_EDITIONS; i++) {
        const uint8_t ed = all[i].edition;
        const unsigned g = all[i].game;
        char line[24], want[24];
        start(BIT(ed), (uint8_t)g);
        CHECK(shelf_game_of(ed) == g && s.edition[g] == ed && shelf_cover(&s, g) == ed);
        CHECK(strcmp(shelf_title(g, ed), all[i].title) == 0 && strcmp(shelf_region(ed), all[i].region) == 0);
        CHECK(strcmp(value(SHELF_ROW_EDITION), all[i].region) == 0);
        for (unsigned v = 0; v < 3u; v++) { /* this game's profile, not another's */
            memset(save.pad_profile, (int)((v + 1u) % 3u), sizeof(save.pad_profile));
            save.pad_profile[g][1] = (uint8_t)v;
            CHECK(strcmp(value(SHELF_ROW_PORT2), v == 0u ? "6-BUTTON" : v == 1u ? "CLASSIC" : "CUSTOM") == 0);
        }
        /* A row for each edition, with its number in the score. */
        for (unsigned e = 0; e < SAT_EDITIONS; e++) {
            if (all[e].game == 1u) {
                uint8_t *const r = &save.sor2_rows[SAT_SAVE_SOR2_INDEX(all[e].edition)][16u * 2u];
                memset(r, 0, 16u);
                r[1] = (uint8_t)(0x10u + e);
                memcpy(r + 5, "XYZ", 3u);
            } else {
                save.scores[all[e].edition][2] = (sat_save_score_t){ 1000u + e, { 'X', 'Y', 'Z', 0 } };
            }
        }
        if (g == 1u) {
            (void)snprintf(want, sizeof(want), "  1%X00 XYZ MAX   ST1", i);
        } else {
            (void)snprintf(want, sizeof(want), "    %u XYZ", 1000u + i);
        }
        CHECK(shelf_score_line(&save, ed, 2u, line) && strcmp(line, want) == 0);
        CHECK(!shelf_score_line(&save, ed, 1u, line) && !shelf_score_line(&save, ed, 3u, line));
    }
}

/* Buttons without a job do nothing, the way back works, and messages are the right ones. */
static void
test_every_button_on_every_screen(void)
{
    static const uint16_t idle[5] = { SAT_BTN_X, SAT_BTN_Y, SAT_BTN_Z, SAT_BTN_L, SAT_BTN_R };
    static const uint16_t leave[4] = { SAT_BTN_A, SAT_BTN_B, SAT_BTN_C, SAT_BTN_START };
    start(0xFFu, SHELF_GAMES);
    CHECK(s.cursor == 0u);
    start(0u, 0u);
    (void)press(SAT_BTN_A);
    CHECK(strcmp(s.message, "THIS GAME IS NOT ON THIS DISC") == 0);
    CHECK(press(0u) == SHELF_NONE && s.message != NULL); /* it stays until the next press */
    (void)press(SAT_BTN_X);
    CHECK(s.message == NULL);

    start(0xFFu, 1u);
    for (unsigned k = 0; k < 10u; k++) { /* on the boxes, then on the tabs */
        if (k == 5u) {
            (void)press(SAT_BTN_DOWN);
        }
        const shelf_t was = s;
        (void)press(idle[k % 5u]);
        CHECK(memcmp(&was, &s, sizeof(s)) == 0);
    }
    CHECK(s.screen == SHELF_TABS && s.tab == 0u);
    (void)press(SAT_BTN_A);
    CHECK(s.screen == SHELF_SOUND && s.message == NULL);
    CHECK(press(SAT_BTN_START) == SHELF_NONE && s.screen == SHELF_SOUND); /* the room's presses */
    s.screen = SHELF_TABS; /* main.c, when the room is left */
    (void)press(SAT_BTN_LEFT);
    CHECK(s.tab == 1u && s.message == NULL);
    (void)press(SAT_BTN_START);
    CHECK(strcmp(s.message, "THE GALLERY IS NOT THERE YET") == 0);
    (void)press(SAT_BTN_RIGHT);
    CHECK(s.tab == 0u);
    (void)press(SAT_BTN_B);
    CHECK(s.screen == SHELF_BOXES);

    (void)press(SAT_BTN_A);
    for (unsigned i = 0; i < 4u; i++) {
        to_row(SHELF_ROW_SCORES);
        (void)press(SAT_BTN_A);
        CHECK(s.screen == SHELF_SCORES);
        for (unsigned k = 0; k < 5u; k++) {
            const shelf_t was = s;
            (void)press(idle[k]);
            CHECK(memcmp(&was, &s, sizeof(s)) == 0);
        }
        CHECK(press(leave[i]) == SHELF_NONE && s.screen == SHELF_CARD);
    }
    const sat_save_t before = save;
    for (unsigned row = 0; row < SHELF_ROW_COUNT; row++) {
        if (shelf_row_shown(&s, row)) {
            to_row(row);
            for (unsigned k = 0; k < 5u; k++) {
                CHECK(press(idle[k]) == SHELF_NONE && s.screen == SHELF_CARD && s.row == row);
            }
        }
    }
    CHECK(memcmp(&before, &save, sizeof(save)) == 0 && s.edition[1] == ED_SOR2_USA);
    /* Only START leaves an optional action out; a new remap begins at the first. */
    bool optional;
    to_row(SHELF_ROW_PORT1);
    (void)press(SAT_BTN_A);
    (void)press(SAT_BTN_A);
    (void)press(SAT_BTN_A);
    CHECK(strcmp(s.message, "THAT BUTTON IS TAKEN") == 0);
    (void)press(SAT_BTN_B);
    (void)press(SAT_BTN_C);
    CHECK(s.remap_at == 3u && shelf_remap_action(&s, &optional) != NULL && optional);
    (void)press(SAT_BTN_DOWN);
    CHECK(s.remap_at == 3u);
    (void)press(SAT_BTN_START);
    CHECK(s.remap_at == 4u);
    (void)press(SAT_BTN_LEFT);
    (void)press(SAT_BTN_A);
    CHECK(s.screen == SHELF_REMAP && s.remap_at == 0u);
    /* The card opens on START GAME, whatever row it was left on. */
    (void)press(SAT_BTN_LEFT);
    CHECK(s.screen == SHELF_CARD && s.row == SHELF_ROW_PORT1);
    (void)press(SAT_BTN_B);
    (void)press(SAT_BTN_A);
    CHECK(s.screen == SHELF_CARD && s.row == SHELF_ROW_START);
    /* LEFT leaves the button screen, whatever else is pressed with it. */
    to_row(SHELF_ROW_PORT1);
    (void)press(SAT_BTN_A);
    (void)press(SAT_BTN_LEFT | SAT_BTN_A);
    CHECK(s.screen == SHELF_CARD && s.remap_at == 0u);
    /* The cursor passes over a row that is not shown. */
    to_row(SHELF_ROW_DISPLAY);
    (void)press(SAT_BTN_DOWN);
    CHECK(!shelf_row_shown(&s, SHELF_ROW_TIMING) && s.row == SHELF_ROW_PORT1);
    (void)press(SAT_BTN_UP);
    CHECK(s.row == SHELF_ROW_DISPLAY);
    /* The three profiles, both ways round. */
    to_row(SHELF_ROW_PORT1);
    save.pad_profile[1][0] = 0u;
    static const uint8_t right[3] = { 1u, 2u, 0u }, left[3] = { 2u, 1u, 0u };
    for (unsigned i = 0; i < 6u; i++) {
        (void)press(i < 3u ? SAT_BTN_RIGHT : SAT_BTN_LEFT);
        CHECK(save.pad_profile[1][0] == (i < 3u ? right[i] : left[i - 3u]) && save.pad_profile[1][1] == 0u);
    }
    /* A profile byte no version writes. */
    save.pad_profile[1][0] = 3u;
    CHECK(strcmp(value(SHELF_ROW_PORT1), "6-BUTTON") == 0);
}

/* Audio, display and timing go back too; SoR3 Europe's 60 Hz is the other bit value. */
static void
test_options_go_back(void)
{
    static const unsigned rows[3] = { SHELF_ROW_AUDIO, SHELF_ROW_DISPLAY, SHELF_ROW_TIMING };
    boot_handoff_t h;
    start(BIT(ED_SOR3_EU), 2u);
    const sat_save_t before = save;
    (void)press(SAT_BTN_A);
    for (unsigned i = 0; i < 3u; i++) {
        to_row(rows[i]);
        (void)press(SAT_BTN_RIGHT);
        CHECK(memcmp(&before, &save, sizeof(save)) != 0);
        if (rows[i] == SHELF_ROW_TIMING) {
            shelf_handoff(&save, ED_SOR3_EU, &h);
            CHECK(h.video_hz == 0u && strcmp(value(SHELF_ROW_TIMING), "60 HZ") == 0);
        }
        (void)press(SAT_BTN_RIGHT);
        CHECK(memcmp(&before, &save, sizeof(save)) == 0);
    }
}

/* Each game and port has its own buttons. */
static void
test_maps_go_to_their_own_game_and_port(void)
{
    static const uint16_t row[2][8] = {
        { SAT_BTN_X, SAT_BTN_Y, SAT_BTN_Z, 0u, 0u, 0u, 0u, 0u },
        { SAT_BTN_L, SAT_BTN_R, SAT_BTN_A, 0u, 0u, 0u, 0u, 0u },
    };
    static const uint8_t none = SAT_MAP_NONE;
    boot_handoff_t h;
    start(0xFFu, 0u);
    const sat_save_t fresh = save;
    (void)press(SAT_BTN_RIGHT);
    (void)press(SAT_BTN_RIGHT); /* SoR3 */
    (void)press(SAT_BTN_A);
    for (unsigned p = 0; p < 2u; p++) {
        to_row(SHELF_ROW_PORT1 + p);
        (void)press(SAT_BTN_A);
        for (unsigned i = 0; i < 8u; i++) {
            (void)press(row[p][i] != 0u ? row[p][i] : SAT_BTN_START);
        }
        CHECK(s.screen == SHELF_CARD);
        if (p == 0u) {
            CHECK(memcmp(save.btn_map[2][1], fresh.btn_map[2][1], 8u) == 0 && save.pad_profile[2][1] == 0u);
        }
    }
    shelf_handoff(&save, ED_SOR3_USA, &h);
    /* A B C X Y Z L R */
    const uint8_t want[2][8] = {
        { none, none, none, SAT_MAP_B, SAT_MAP_C, SAT_MAP_A, none, none },
        { SAT_MAP_A, none, none, none, none, none, SAT_MAP_B, SAT_MAP_C },
    };
    CHECK(memcmp(h.btn_map, want, sizeof(want)) == 0);
    CHECK(memcmp(save.btn_map[0], fresh.btn_map[0], 2u * sizeof(save.btn_map[0])) == 0);
    save.btn_map[0][0][0] = SAT_MAP_X; /* SoR1's, and SoR2's */
    save.btn_map[1][1][7] = SAT_MAP_Y;
    for (uint8_t e = 0; e < SAT_EDITIONS; e++) {
        shelf_handoff(&save, e, &h);
        CHECK(memcmp(h.btn_map, save.btn_map[shelf_game_of(e)], sizeof(h.btn_map)) == 0);
    }
}

static void
test_furthest_stage(void)
{
    boot_handoff_t h;
    start(0xFFu, 1u);
    (void)press(SAT_BTN_A);
    to_row(SHELF_ROW_STAGE);
    for (unsigned c = 0; c < 8u; c++) { /* any character's counts */
        memset(save.highest_stage, 0, sizeof(save.highest_stage));
        save.start_stage[ED_SOR2_USA] = 0u;
        save.highest_stage[ED_SOR2_USA][c] = 3u;
        (void)press(SAT_BTN_LEFT);
        CHECK(save.start_stage[ED_SOR2_USA] == 3u);
    }
    for (uint8_t top = 1u; top <= 8u; top++) { /* the title, then 2 to the furthest, and round */
        memset(save.highest_stage, 0, sizeof(save.highest_stage));
        save.start_stage[ED_SOR2_USA] = 0u;
        save.highest_stage[ED_SOR2_USA][0] = top;
        for (uint8_t n = 2u; n <= top; n++) {
            (void)press(SAT_BTN_RIGHT);
            CHECK(save.start_stage[ED_SOR2_USA] == n);
        }
        (void)press(SAT_BTN_RIGHT);
        CHECK(save.start_stage[ED_SOR2_USA] == 0u);
    }
    save.highest_stage[ED_SOR2_USA][7] = 200u; /* no game has a ninth stage */
    save.start_stage[ED_SOR2_USA] = 0u;
    (void)press(SAT_BTN_LEFT);
    CHECK(save.start_stage[ED_SOR2_USA] == 8u);
    save.start_stage[ED_SOR2_USA] = 200u;
    shelf_handoff(&save, ED_SOR2_USA, &h);
    CHECK(h.start_stage == 8u);
    /* Stage 1 is the title's own: nothing to choose, and never handed over. */
    save.highest_stage[ED_SOR2_USA][7] = 1u;
    for (unsigned c = 0; c < 7u; c++) {
        save.highest_stage[ED_SOR2_USA][c] = 0u;
    }
    save.start_stage[ED_SOR2_USA] = 1u;
    shelf_handoff(&save, ED_SOR2_USA, &h);
    CHECK(h.start_stage == 0u && strcmp(value(SHELF_ROW_STAGE), "TITLE") == 0);
    (void)press(SAT_BTN_RIGHT);
    CHECK(save.start_stage[ED_SOR2_USA] == 0u);
}

/* Frames until box 1 is still, `copied` from frame `from` on. */
static unsigned
turn_until_still(shelf_turn_t *t, unsigned from, bool readable, unsigned *changes)
{
    unsigned n = 0u;
    do {
        (void)shelf_turn_want(t, &s, readable);
        const unsigned at = t->spin[1];
        if (shelf_turn_step(t, n >= from)) {
            CHECK(at == SHELF_SPIN_FRAMES / 2u); /* seen from behind */
            (*changes)++;
        }
        n++;
    } while (t->spin[1] != 0u && n < 500u);
    return n;
}

static void
test_the_turn(void)
{
    unsigned changes = 0u;
    start(0xFFu, 1u);
    const shelf_turn_t still = {
        { 0u, 1u, 2u }, { ED_SOR1_USA, ED_SOR2_USA, ED_SOR3_USA }, { 0u, 0u, 0u }, 3u, SHELF_NONE, 0u,
    };
    shelf_turn_t t = still;
    CHECK(!shelf_turn_want(&t, &s, true) && !shelf_turn_step(&t, false) && memcmp(&t, &still, sizeof(t)) == 0);
    s.edition[1] = ED_SOR2_JP;
    CHECK(shelf_turn_want(&t, &s, true) && t.box == 1u && t.wanted == ED_SOR2_JP);
    CHECK(!shelf_turn_step(&t, true)); /* not before the box shows its back */
    CHECK(turn_until_still(&t, 0u, true, &changes) < SHELF_SPIN_FRAMES && changes == 1u);
    CHECK(t.slot[1] == 3u && t.spare == 1u && t.edition[1] == ED_SOR2_JP && t.box == SHELF_NONE);
    /* A slow copy holds the box at its back; another choice begins it anew. */
    s.edition[1] = ED_SOR2_EU;
    for (unsigned n = 0; n < 100u; n++) {
        CHECK(shelf_turn_want(&t, &s, true) == (n == 0u) && !shelf_turn_step(&t, false));
    }
    CHECK(t.spin[1] == SHELF_SPIN_FRAMES / 2u);
    s.edition[1] = ED_SOR2_USA;
    CHECK(shelf_turn_want(&t, &s, true) && t.wanted == ED_SOR2_USA);
    /* The covers cannot be read any more: the turn ends with the old one. */
    changes = 0u;
    CHECK(turn_until_still(&t, 0u, false, &changes) <= SHELF_SPIN_FRAMES && changes == 0u);
    CHECK(t.edition[1] == ED_SOR2_JP && t.slot[1] == 3u);
    CHECK(!shelf_turn_want(&t, &s, false) && t.box == SHELF_NONE);
    CHECK(shelf_turn_want(&t, &s, true) && t.box == 1u); /* and starts again when they can */
    /* Every box turns, frame by frame, and only that one. */
    for (unsigned g = 0; g < SHELF_GAMES; g++) {
        start(0xFFu, 0u);
        t = still;
        s.edition[g] = g == 0u ? ED_SOR1_JP : g == 1u ? ED_SOR2_JP : ED_SOR3_JP;
        CHECK(shelf_turn_want(&t, &s, true) && t.box == g && t.spin[g] == 1u);
        for (unsigned n = 1u; n < SHELF_SPIN_FRAMES; n++) {
            CHECK(t.spin[g] == n && t.edition[g] == (n <= SHELF_SPIN_FRAMES / 2u ? still.edition[g] : s.edition[g]));
            CHECK(shelf_turn_step(&t, true) == (n == SHELF_SPIN_FRAMES / 2u) && !shelf_turn_want(&t, &s, true));
        }
        shelf_turn_t done = still;
        done.slot[g] = 3u;
        done.spare = (uint8_t)g;
        done.edition[g] = done.wanted = s.edition[g];
        CHECK(memcmp(&t, &done, sizeof(t)) == 0);
    }
    /* All three chosen at once: one after the other, and all end still. */
    start(0xFFu, 0u);
    t = still;
    s.edition[0] = ED_SOR1_JP;
    s.edition[1] = ED_SOR2_JP;
    s.edition[2] = ED_SOR3_JP;
    for (unsigned n = 0; n < 4u * SHELF_SPIN_FRAMES; n++) {
        (void)shelf_turn_want(&t, &s, true);
        (void)shelf_turn_step(&t, true);
    }
    CHECK(memcmp(t.edition, s.edition, sizeof(t.edition)) == 0 && t.box == SHELF_NONE);
    CHECK(t.spin[0] == 0u && t.spin[1] == 0u && t.spin[2] == 0u);
}

static void
test_tabs_and_scores(void)
{
    char line[24];
    start(0xFFu, 0u);
    (void)press(SAT_BTN_DOWN);
    (void)press(SAT_BTN_RIGHT);
    CHECK(press(SAT_BTN_A) == SHELF_NONE && s.screen == SHELF_TABS && s.message != NULL);
    (void)press(SAT_BTN_RIGHT);
    (void)press(SAT_BTN_UP);
    CHECK(s.screen == SHELF_BOXES && s.cursor == 0u);
    CHECK(!shelf_score_line(&save, ED_SOR2_JP, 0u, line) && !shelf_score_line(&save, ED_SOR1_USA, 0u, line));
    static const uint8_t row[16] = { 0x12, 0x34, 0x50, 0x0E, 0x06, 'C', 'W', 0x01 };
    memcpy(&save.sor2_rows[1][16u * 9u], row, sizeof(row));
    CHECK(shelf_score_line(&save, ED_SOR2_JP, 9u, line) && strcmp(line, "123450 CW  SAMMY ST8") == 0);
    /* The ROM's names ($00664A) by row byte 4 / 2, and the stages by byte 3 / 2. */
    static const char *const who[4] = { "MAX  ", "AXEL ", "BLAZE", "SKATE" };
    static const char *const stage[9] = { "ST1", "ST2", "ST3", "ST4", "ST5", "ST6", "ST7", "ST8", "END" };
    for (unsigned k = 0; k < 36u; k++) {
        char want[24];
        uint8_t *const r = save.sor2_rows[0];
        memcpy(r, row, sizeof(row));
        r[4] = (uint8_t)(2u * (k % 4u));
        r[3] = (uint8_t)(2u * (k / 4u));
        (void)snprintf(want, sizeof(want), "123450 CW  %s %s", who[k % 4u], stage[k / 4u]);
        CHECK(shelf_score_line(&save, ED_SOR2_USA, 0u, line) && strcmp(line, want) == 0 && strlen(line) <= 21u);
    }
    /* Bytes the game never writes stay inside the tables; initials outside ASCII are blanks. */
    static const uint8_t odd[16] = { 0x12, 0x34, 0x50, 0xFF, 0x08, 0x7F, 0x1F, 0x7E };
    memcpy(save.sor2_rows[0], odd, sizeof(odd));
    CHECK(shelf_score_line(&save, ED_SOR2_USA, 0u, line) && strcmp(line, "123450   ~ MAX   END") == 0);
    save.sor2_rows[0][3] = 0x12u; /* the first one past END */
    CHECK(shelf_score_line(&save, ED_SOR2_USA, 0u, line) && strcmp(line, "123450   ~ MAX   END") == 0);
    CHECK(!shelf_score_line(&save, ED_SOR2_EU, 9u, line));
    for (unsigned t = 0; t < sizeof(save.sor2_rows) / sizeof(save.sor2_rows[0]); t++) memcpy(&save.sor2_rows[t][16u * 9u], row, sizeof(row));
    CHECK(shelf_score_line(&save, ED_SOR2_EU, 9u, line) && strcmp(line, "123450 CW  SKATE ST8") == 0);
    save.scores[ED_SOR1_JP][0] = (sat_save_score_t){ 4294967295u, { 'A', 'B', 'C', 0 } };
    CHECK(shelf_score_line(&save, ED_SOR1_JP, 0u, line) && strcmp(line, "94967295 ABC") == 0);
}

/* Y stops and starts the shelf's song where the shelf says so, and nothing else (M1.3-polish). */
static void
test_menu_music(void)
{
    start(0xFFu, 1u);
    CHECK(save.menu_music_off == 0u); /* it plays until it is turned off */
    CHECK(press(SAT_BTN_Y) == SHELF_NONE && save.menu_music_off == 1u);
    CHECK(s.screen == SHELF_BOXES && s.cursor == 1u);
    (void)press(SAT_BTN_DOWN);
    CHECK(press(SAT_BTN_Y) == SHELF_NONE && save.menu_music_off == 0u && s.screen == SHELF_TABS);
    (void)press(SAT_BTN_UP);
    (void)press(SAT_BTN_A);
    CHECK(s.screen == SHELF_CARD);
    const sat_save_t before = save;
    CHECK(press(SAT_BTN_Y) == SHELF_NONE && memcmp(&before, &save, sizeof(save)) == 0);
    /* A button remap takes Y as a button. */
    s.screen = SHELF_REMAP;
    (void)press(SAT_BTN_Y);
    CHECK(save.menu_music_off == 0u);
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
        /* Cut off anywhere: nothing can be launched, and nothing past the end is read (ASan). */
        for (size_t cut = 0; cut <= n; cut++) {
            uint8_t *const part = malloc(cut + 1u);
            memcpy(part + 1, blob, cut);
            const uint8_t got = shelf_playable(part + 1, (uint32_t)cut);
            free(part);
            if (cut < n && got != 0u) {
                return 3;
            }
        }
        return 0;
    }
    test_only_playable_editions();
    test_launch_and_defaults();
    test_options_reach_the_handoff_and_the_save();
    test_remap();
    test_words_name_their_values();
    test_each_edition_shows_its_own();
    test_every_button_on_every_screen();
    test_options_go_back();
    test_maps_go_to_their_own_game_and_port();
    test_furthest_stage();
    test_the_turn();
    test_tabs_and_scores();
    test_menu_music();
    if (failures == 0) {
        printf("shelf_model OK\n");
    }
    return failures != 0;
}
