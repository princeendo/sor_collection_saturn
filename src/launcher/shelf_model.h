#ifndef SHELF_MODEL_H
#define SHELF_MODEL_H

/*
 * The shelf's menus without their drawing (M1.2, master plan §7): what can be
 * launched, which options exist, and what goes into boot_handoff_t and
 * SOR_COLL_01. No Yaul here (tests/c/test_shelf_model.c); ui_shelf.c draws it.
 */

#include <stdbool.h>
#include <stdint.h>

#include "boot_handoff.h"
#include "sat_bup.h"

#define SHELF_GAMES 3u
#define SHELF_NONE  0xFFu /* no edition, no launch */

typedef enum {
    SHELF_BOXES,  /* the three boxes */
    SHELF_TABS,   /* Sound Room, Gallery */
    SHELF_CARD,   /* the launch card */
    SHELF_SCORES,
    SHELF_REMAP,  /* one port's buttons */
    SHELF_SOUND,  /* the Sound Room (ui_jukebox.c); main.c brings the tabs back */
} shelf_screen_t;

typedef enum {
    SHELF_ROW_START,
    SHELF_ROW_EDITION,
    SHELF_ROW_STAGE,
    SHELF_ROW_AUDIO,
    SHELF_ROW_DISPLAY,
    SHELF_ROW_TIMING, /* only for an edition whose game runs at 50 Hz too */
    SHELF_ROW_PORT1,
    SHELF_ROW_PORT2,
    SHELF_ROW_SCORES,
    SHELF_ROW_COUNT,
} shelf_row_t;

typedef struct {
    uint8_t playable;             /* bit e: edition e can be launched */
    uint8_t screen;               /* shelf_screen_t */
    uint8_t cursor;               /* the box in front: game 0-2 */
    uint8_t tab;                  /* 0 Sound Room, 1 Gallery */
    uint8_t row;                  /* shelf_row_t */
    uint8_t edition[SHELF_GAMES]; /* chosen edition, SHELF_NONE when the game cannot be launched */
    uint8_t remap_port;
    uint8_t remap_at;             /* the action asked for, index into the remap order */
    uint8_t remap[8];             /* the map being made */
    const char *message;          /* until the next press; NULL none */
} shelf_t;

/* Where MANIFEST.BIN's extension begins (sat_manifest.h); 0 when it is missing
 * or damaged. */
uint32_t shelf_manifest_extension(const uint8_t *manifest, uint32_t size);
/* Editions MANIFEST.BIN's extension marks playable, as bits; 0 when the
 * extension is missing or damaged. */
uint8_t shelf_playable(const uint8_t *manifest, uint32_t size);

/* The game (0-2) of an edition, and its title and region as the card shows them. */
unsigned shelf_game_of(uint8_t edition);
const char *shelf_title(unsigned game, uint8_t edition);
const char *shelf_region(uint8_t edition);
/* The edition whose cover the box shows (the USA one when none can be launched). */
uint8_t shelf_cover(const shelf_t *s, unsigned game);

/* The turn that changes a box's cover: one box at a time; the new cover is
 * copied into the spare slot while the box turns and goes on when it shows its
 * back, where the box waits for the copy. */
#define SHELF_SPIN_FRAMES 48u
typedef struct {
    uint8_t slot[SHELF_GAMES];    /* where each box's cover is */
    uint8_t edition[SHELF_GAMES]; /* and whose it is */
    uint8_t spin[SHELF_GAMES];    /* frames into its turn, 0 still */
    uint8_t spare;                /* the slot not shown */
    uint8_t box;                  /* the box waiting for a cover, or SHELF_NONE */
    uint8_t wanted;               /* the edition being copied */
} shelf_turn_t;
/* A frame's two steps. The first is true when the copy (box, wanted) has to
 * begin anew. No readable covers: a turn goes on with the cover the box has.
 * The second, told whether the copy is whole, is true when the cover changed. */
bool shelf_turn_want(shelf_turn_t *t, const shelf_t *s, bool readable);
bool shelf_turn_step(shelf_turn_t *t, bool copied);

void shelf_init(shelf_t *s, const sat_save_t *save, uint8_t playable, uint8_t cursor);
/* One frame's new presses (raw SAT_BTN_* of both ports). Option changes go
 * into `save`. Returns the edition to launch, or SHELF_NONE. */
uint8_t shelf_step(shelf_t *s, sat_save_t *save, uint16_t pressed);

bool shelf_row_shown(const shelf_t *s, unsigned row);
/* A card row's name and value ("" for a row that only opens something). */
const char *shelf_row_name(unsigned row);
void shelf_row_value(const shelf_t *s, const sat_save_t *save, unsigned row, char out[20]);
/* The action the remap screen asks for, and whether START may skip it. */
const char *shelf_remap_action(const shelf_t *s, bool *optional);
/* Line n (0-9, the best first) of an edition's high scores, at most 21 characters
 * (the card's width); false when there is none. */
bool shelf_score_line(const sat_save_t *save, uint8_t edition, unsigned n, char out[24]);

/* boot_handoff_t's options from the save, for a launch of `edition`. The
 * caller seals the handoff. */
void shelf_handoff(const sat_save_t *save, uint8_t edition, boot_handoff_t *h);

#endif
