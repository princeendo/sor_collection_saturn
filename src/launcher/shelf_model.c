#include "shelf_model.h"

#include <stdio.h>
#include <string.h>

#include "sat_crc32.h"
#include "sat_manifest.h"
#include "sat_pad.h"

#define REMAP_NEEDED 3u /* attack, jump and special: a map without them cannot be played */

/* Editions of each game in the order the card offers them. */
static const uint8_t k_editions[SHELF_GAMES][3] = {
    { ED_SOR1_USA, ED_SOR1_JP, SHELF_NONE },
    { ED_SOR2_USA, ED_SOR2_JP, ED_SOR2_EU },
    { ED_SOR3_USA, ED_SOR3_JP, ED_SOR3_EU },
};
static const uint16_t k_buttons[8] = { /* btn_map's order */
    SAT_BTN_A, SAT_BTN_B, SAT_BTN_C, SAT_BTN_X, SAT_BTN_Y, SAT_BTN_Z, SAT_BTN_L, SAT_BTN_R,
};
static const struct {
    uint8_t action;
    const char *name;
} k_remap[8] = {
    { SAT_MAP_B, "ATTACK (B)" }, { SAT_MAP_C, "JUMP (C)" }, { SAT_MAP_A, "SPECIAL (A)" },
    { SAT_MAP_BACK, "BACK ATTACK (B+C)" }, { SAT_MAP_X, "X" }, { SAT_MAP_Y, "Y" }, { SAT_MAP_Z, "Z" },
    { SAT_MAP_MODE, "MODE" },
};

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }

uint32_t
shelf_manifest_extension(const uint8_t *m, uint32_t size)
{
    if (size < 8u) {
        return 0u;
    }
    const uint32_t at = 8u + 24u * be16(m + 6) + 4u;
    if (at + 12u > size || be32(m + at) != SAT_MANIFEST_EXT_MAGIC) {
        return 0u;
    }
    const uint32_t body = 12u + 8u * be16(m + at + 4u) + 32u * be16(m + at + 6u) + 20u * be16(m + at + 8u);
    return at + body + 4u > size || be32(m + at + body) != sat_crc32(m + at, body) ? 0u : at;
}

uint8_t
shelf_playable(const uint8_t *m, uint32_t size)
{
    const uint32_t at = shelf_manifest_extension(m, size);
    if (at == 0u) {
        return 0u;
    }
    const uint32_t editions = be16(m + at + 4u);
    uint8_t out = 0u;
    for (uint32_t i = 0; i < editions; i++) {
        const uint8_t *const e = m + at + 12u + 8u * i;
        if (e[0] < SAT_EDITIONS && e[3] != 0u) {
            out |= (uint8_t)(1u << e[0]);
        }
    }
    return out;
}

unsigned
shelf_game_of(uint8_t edition)
{
    return edition <= ED_SOR1_JP ? 0u : edition <= ED_SOR2_JP || edition == ED_SOR2_EU ? 1u : 2u;
}

static bool
is_japan(uint8_t edition)
{
    return edition == ED_SOR1_JP || edition == ED_SOR2_JP || edition == ED_SOR3_JP;
}

static bool
is_europe(uint8_t edition)
{
    return edition == ED_SOR2_EU || edition == ED_SOR3_EU;
}

const char *
shelf_title(unsigned game, uint8_t edition)
{
    static const char *const west[SHELF_GAMES] = { "STREETS OF RAGE", "STREETS OF RAGE 2", "STREETS OF RAGE 3" };
    static const char *const japan[SHELF_GAMES] = { "BARE KNUCKLE", "BARE KNUCKLE II", "BARE KNUCKLE III" };
    return (is_japan(edition) ? japan : west)[game];
}

const char *
shelf_region(uint8_t edition)
{
    return is_japan(edition) ? "JAPAN" : is_europe(edition) ? "EUROPE" : "USA";
}

uint8_t
shelf_cover(const shelf_t *s, unsigned game)
{
    return s->edition[game] != SHELF_NONE ? s->edition[game] : k_editions[game][0];
}

static bool
can_launch(const shelf_t *s, uint8_t edition)
{
    return edition < SAT_EDITIONS && (s->playable >> edition & 1u) != 0u;
}

bool
shelf_turn_want(shelf_turn_t *t, const shelf_t *s, bool readable)
{
    if (!readable) {
        t->box = SHELF_NONE;
        return false;
    }
    for (uint8_t g = 0; g < SHELF_GAMES && t->box == SHELF_NONE; g++) {
        if (t->spin[g] == 0u && shelf_cover(s, g) != t->edition[g]) {
            t->box = g;
            t->spin[g] = 1u;
            t->wanted = shelf_cover(s, g);
            return true;
        }
    }
    if (t->box != SHELF_NONE && shelf_cover(s, t->box) != t->wanted) {
        t->wanted = shelf_cover(s, t->box);
        return true;
    }
    return false;
}

bool
shelf_turn_step(shelf_turn_t *t, bool copied)
{
    const uint8_t b = t->box;
    const bool change = b != SHELF_NONE && copied && t->spin[b] == SHELF_SPIN_FRAMES / 2u;
    if (change) {
        const uint8_t old = t->slot[b];
        t->slot[b] = t->spare;
        t->edition[b] = t->wanted;
        t->spare = old;
        t->box = SHELF_NONE;
    }
    for (unsigned g = 0; g < SHELF_GAMES; g++) {
        if (t->spin[g] != 0u && !(t->box == g && t->spin[g] == SHELF_SPIN_FRAMES / 2u)) {
            t->spin[g] = (uint8_t)((t->spin[g] + 1u) % SHELF_SPIN_FRAMES);
        }
    }
    return change;
}

void
shelf_init(shelf_t *s, const sat_save_t *save, uint8_t playable, uint8_t cursor)
{
    memset(s, 0, sizeof(*s));
    s->playable = playable;
    s->cursor = cursor < SHELF_GAMES ? cursor : 0u;
    for (unsigned g = 0; g < SHELF_GAMES; g++) {
        const uint8_t last = save->last_edition[g];
        s->edition[g] = SHELF_NONE;
        if (can_launch(s, last) && shelf_game_of(last) == g) {
            s->edition[g] = last;
        }
        for (unsigned i = 0; i < 3u && s->edition[g] == SHELF_NONE; i++) {
            if (can_launch(s, k_editions[g][i])) {
                s->edition[g] = k_editions[g][i];
            }
        }
    }
}

/* The highest stage any character reached. The game asks for the character
 * after the launch, so the card cannot cap by one. */
static uint8_t
stage_limit(const sat_save_t *save, uint8_t edition)
{
    uint8_t top = 0u;
    for (unsigned c = 0; c < 8u; c++) {
        if (save->highest_stage[edition][c] > top) {
            top = save->highest_stage[edition][c];
        }
    }
    return top < 8u ? top : 8u;
}

/* 0, the title, or 2 and up: a new game from the title begins at stage 1, and
 * the game takes a start stage of 1 for just that (sor2_sat_main.c). */
static uint8_t
stage_of(const sat_save_t *save, uint8_t edition)
{
    const uint8_t limit = stage_limit(save, edition);
    const uint8_t stage = save->start_stage[edition] < limit ? save->start_stage[edition] : limit;
    return stage < 2u ? 0u : stage;
}

/* 1: 50 logic ticks a second. SoR3 Europe's speeds are made for that, so it
 * is that edition's default (Q-002 (d)). */
static uint8_t
hz_of(const sat_save_t *save, uint8_t edition)
{
    return (uint8_t)((save->video_hz >> edition & 1u) ^ (edition == ED_SOR3_EU ? 1u : 0u));
}

static uint8_t *
profile_of(sat_save_t *save, const shelf_t *s, unsigned row)
{
    return &save->pad_profile[s->cursor][row - SHELF_ROW_PORT1];
}

bool
shelf_row_shown(const shelf_t *s, unsigned row)
{
    /* SoR2 Europe has a 50 Hz mode and SoR3 Europe is to have one. SoR1's (M3.3-user) is not offered. */
    return row != SHELF_ROW_TIMING || is_europe(s->edition[s->cursor]);
}

/* `n` choices, one step left or right, round the end. */
static uint8_t
turn(uint8_t v, unsigned n, bool right)
{
    return (uint8_t)((v + (right ? 1u : n - 1u)) % n);
}

static void
change(shelf_t *s, sat_save_t *save, bool right)
{
    const unsigned g = s->cursor;
    const uint8_t ed = s->edition[g];
    switch (s->row) {
    case SHELF_ROW_EDITION: {
        uint8_t i = 0u;
        while (k_editions[g][i] != ed) {
            i++;
        }
        do {
            i = turn(i, 3u, right);
        } while (!can_launch(s, k_editions[g][i]));
        s->edition[g] = k_editions[g][i];
        break;
    }
    case SHELF_ROW_STAGE: { /* title, 2, 3, ... */
        const uint8_t stage = stage_of(save, ed), limit = stage_limit(save, ed);
        const uint8_t at = turn(stage != 0u ? (uint8_t)(stage - 1u) : 0u, limit < 2u ? 1u : limit, right);
        save->start_stage[ed] = at != 0u ? (uint8_t)(at + 1u) : 0u;
        break;
    }
    case SHELF_ROW_AUDIO:
        save->audio_mode = save->audio_mode == 0u;
        break;
    case SHELF_ROW_DISPLAY:
        save->sprite_mode = save->sprite_mode == 0u;
        break;
    case SHELF_ROW_TIMING:
        save->video_hz ^= (uint8_t)(1u << ed);
        break;
    case SHELF_ROW_PORT1:
    case SHELF_ROW_PORT2:
        *profile_of(save, s, s->row) = turn(*profile_of(save, s, s->row), 3u, right);
        break;
    default:
        break;
    }
}

static void
remap_step(shelf_t *s, sat_save_t *save, uint16_t pressed)
{
    if ((pressed & SAT_BTN_LEFT) != 0u) {
        s->screen = SHELF_CARD;
        return;
    }
    unsigned i = 0u;
    while (i < 8u && (pressed & k_buttons[i]) == 0u) {
        i++;
    }
    if (i < 8u) {
        if (s->remap[i] != SAT_MAP_NONE) {
            s->message = "THAT BUTTON IS TAKEN";
            return;
        }
        s->remap[i] = k_remap[s->remap_at].action;
    } else if ((pressed & SAT_BTN_START) == 0u || s->remap_at < REMAP_NEEDED) {
        return;
    }
    if (++s->remap_at == 8u) {
        memcpy(save->btn_map[s->cursor][s->remap_port], s->remap, sizeof(s->remap));
        save->pad_profile[s->cursor][s->remap_port] = SAT_PAD_PROFILE_CUSTOM;
        s->screen = SHELF_CARD;
    }
}

static uint8_t
card_step(shelf_t *s, sat_save_t *save, uint16_t pressed)
{
    const bool enter = (pressed & (SAT_BTN_A | SAT_BTN_C)) != 0u;
    if ((pressed & SAT_BTN_START) != 0u || (enter && s->row == SHELF_ROW_START)) {
        return s->edition[s->cursor];
    }
    if ((pressed & SAT_BTN_B) != 0u) {
        s->screen = SHELF_BOXES;
    } else if ((pressed & (SAT_BTN_UP | SAT_BTN_DOWN)) != 0u) {
        do {
            s->row = turn(s->row, SHELF_ROW_COUNT, (pressed & SAT_BTN_DOWN) != 0u);
        } while (!shelf_row_shown(s, s->row));
    } else if (enter && s->row == SHELF_ROW_SCORES) {
        s->screen = SHELF_SCORES;
    } else if (enter && s->row >= SHELF_ROW_PORT1) {
        s->screen = SHELF_REMAP;
        s->remap_port = (uint8_t)(s->row - SHELF_ROW_PORT1);
        s->remap_at = 0u;
        memset(s->remap, SAT_MAP_NONE, sizeof(s->remap));
    } else if (enter || (pressed & (SAT_BTN_LEFT | SAT_BTN_RIGHT)) != 0u) {
        change(s, save, (pressed & SAT_BTN_LEFT) == 0u);
    }
    return SHELF_NONE;
}

uint8_t
shelf_step(shelf_t *s, sat_save_t *save, uint16_t pressed)
{
    if (pressed == 0u) {
        return SHELF_NONE;
    }
    const bool enter = (pressed & (SAT_BTN_A | SAT_BTN_C | SAT_BTN_START)) != 0u;
    s->message = NULL;
    if ((pressed & SAT_BTN_Y) != 0u && s->screen <= SHELF_TABS) {
        save->menu_music_off ^= 1u;
        return SHELF_NONE;
    }
    switch (s->screen) {
    case SHELF_CARD:
        return card_step(s, save, pressed);
    case SHELF_SCORES:
        if ((pressed & (SAT_BTN_A | SAT_BTN_B | SAT_BTN_C | SAT_BTN_START)) != 0u) {
            s->screen = SHELF_CARD;
        }
        break;
    case SHELF_REMAP:
        remap_step(s, save, pressed);
        break;
    case SHELF_SOUND: /* jukebox_model.c takes the presses */
        break;
    case SHELF_TABS:
        if ((pressed & (SAT_BTN_UP | SAT_BTN_B)) != 0u) {
            s->screen = SHELF_BOXES;
        } else if ((pressed & (SAT_BTN_LEFT | SAT_BTN_RIGHT)) != 0u) {
            s->tab ^= 1u;
        } else if (enter && s->tab == 0u) {
            s->screen = SHELF_SOUND;
        } else if (enter) {
            s->message = "THE GALLERY IS NOT THERE YET";
        }
        break;
    default:
        if ((pressed & (SAT_BTN_LEFT | SAT_BTN_RIGHT)) != 0u) {
            s->cursor = turn(s->cursor, SHELF_GAMES, (pressed & SAT_BTN_LEFT) == 0u);
        } else if ((pressed & SAT_BTN_DOWN) != 0u) {
            s->screen = SHELF_TABS;
        } else if (enter && s->edition[s->cursor] == SHELF_NONE) {
            s->message = "THIS GAME IS NOT ON THIS DISC";
        } else if (enter) {
            s->screen = SHELF_CARD;
            s->row = SHELF_ROW_START;
        }
        break;
    }
    return SHELF_NONE;
}

const char *
shelf_row_name(unsigned row)
{
    static const char *const names[SHELF_ROW_COUNT] = {
        "START GAME", "EDITION", "START AT", "AUDIO", "DISPLAY", "TIMING", "PORT 1", "PORT 2", "HIGH SCORES",
    };
    return names[row];
}

void
shelf_row_value(const shelf_t *s, const sat_save_t *save, unsigned row, char out[20])
{
    static const char *const profiles[3] = { "6-BUTTON", "CLASSIC", "CUSTOM" };
    const uint8_t ed = s->edition[s->cursor];
    const char *text = "";
    switch (row) {
    case SHELF_ROW_EDITION:
        text = shelf_region(ed);
        break;
    case SHELF_ROW_STAGE:
        if (stage_of(save, ed) != 0u) {
            (void)snprintf(out, 20u, "STAGE %u", (unsigned)stage_of(save, ed));
            return;
        }
        text = "TITLE";
        break;
    case SHELF_ROW_AUDIO:
        text = save->audio_mode == 0u ? "STREAMED" : "SYNTH";
        break;
    case SHELF_ROW_DISPLAY:
        text = save->sprite_mode == 0u ? "SMOOTH" : "ORIGINAL";
        break;
    case SHELF_ROW_TIMING:
        text = hz_of(save, ed) == 0u ? "60 HZ" : "50 HZ";
        break;
    case SHELF_ROW_PORT1:
    case SHELF_ROW_PORT2:
        text = profiles[save->pad_profile[s->cursor][row - SHELF_ROW_PORT1] % 3u];
        break;
    default:
        break;
    }
    (void)snprintf(out, 20u, "%s", text);
}

const char *
shelf_remap_action(const shelf_t *s, bool *optional)
{
    *optional = s->remap_at >= REMAP_NEEDED;
    return k_remap[s->remap_at].name;
}

static char
printable(uint8_t c)
{
    return c >= 0x20u && c < 0x7Fu ? (char)c : ' ';
}

bool
shelf_score_line(const sat_save_t *save, uint8_t edition, unsigned n, char out[24])
{
    if (shelf_game_of(edition) == 1u) {
        /* SoR2's own row ($00BAD4): BCD score, stage in twos (8: the game was
         * finished; the game prints ':'), character in twos, initials. The
         * names' order is the ROM's ($00664A, $00666A). */
        const char *const who[4] = { "MAX", "AXEL", "BLAZE", is_japan(edition) ? "SAMMY" : "SKATE" };
        const uint8_t *const r = &save->sor2_rows[SAT_SAVE_SOR2_INDEX(edition)][16u * n];
        const unsigned long score = (unsigned long)r[0] << 16 | (unsigned long)r[1] << 8 | r[2];
        if (score == 0u) {
            return false;
        }
        static const char *const stages[9] = { "ST1", "ST2", "ST3", "ST4", "ST5", "ST6", "ST7", "ST8", "END" };
        (void)snprintf(out, 24u, "%6lX %c%c%c %-5s %s", score, printable(r[5]), printable(r[6]), printable(r[7]),
            who[r[4] / 2u % 4u], stages[r[3] / 2u < 8u ? r[3] / 2u : 8u]);
        return true;
    }
    const sat_save_score_t *const e = &save->scores[edition][n];
    if (e->score == 0u) {
        return false;
    }
    (void)snprintf(out, 24u, "%8lu %c%c%c", (unsigned long)(e->score % 100000000u), printable(e->initials[0]),
        printable(e->initials[1]), printable(e->initials[2]));
    return true;
}

void
shelf_handoff(const sat_save_t *save, uint8_t edition, boot_handoff_t *h)
{
    const unsigned g = shelf_game_of(edition);
    h->edition_id = edition;
    h->audio_mode = save->audio_mode;
    h->sprite_mode = save->sprite_mode;
    h->video_hz = hz_of(save, edition);
    h->start_stage = stage_of(save, edition);
    h->last_shelf_cursor = (uint8_t)g;
    memcpy(h->pad_profile, save->pad_profile[g], sizeof(h->pad_profile));
    memcpy(h->btn_map, save->btn_map[g], sizeof(h->btn_map));
}
