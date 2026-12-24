#ifndef JUKEBOX_MODEL_H
#define JUKEBOX_MODEL_H

/*
 * The Sound Room without its drawing or its sound (M1.3-sound, master plan
 * §4.2): what the disc has, the selection, the clock and loop counter, what may
 * be asked for, and the meters' arithmetic. No Yaul here
 * (tests/c/test_jukebox_model.c); ui_jukebox.c plays and draws it.
 *
 * The lists come from the disc: MANIFEST.BIN's extension names the songs and
 * their loops and GALLERY/SNDROOM.PAK their titles, composers and requests. A
 * game is listed when at least one of its songs is there.
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_pak.h"
#include "sat_sound_provider.h"

#define ROOM_GAMES  3u
#define ROOM_SONGS  96u /* of all games; bgm_tables.json has 43 */
#define ROOM_NONE   0xFFu
#define ROOM_START_LIMIT 600u /* frames a song may take to start: a CD that does not answer */

/* SNDROOM.PAK's composer bits. */
#define ROOM_KOSHIRO   1u
#define ROOM_KAWASHIMA 2u

typedef struct {
    const char *title; /* in the catalogue; NULL: not in it */
    uint8_t composers; /* 0 not known */
    bool loops;
    uint32_t loop_start, loop_end, total; /* samples at 32,000 Hz */
} room_song_t;

typedef struct {
    uint8_t number;      /* 1-3 */
    uint8_t first, count; /* into songs[] and tracks[] */
    const char *sfx_pak; /* NULL: not on the disc */
    const char *core_pak; /* what Synthesized mode needs, NULL: not on the disc or no driver yet */
} room_game_t;

typedef enum {
    ROOM_STOPPED,
    ROOM_STARTING, /* the CD seeks, the FIFO fills */
    ROOM_PLAYING,
    ROOM_ENDED,    /* a song without a loop is over */
} room_state_t;

/* What a frame's presses ask of the sound (ui_jukebox.c does it). */
enum {
    ROOM_DO_PLAY = 1u,   /* start songs[game.first + song] in `mode` */
    ROOM_DO_STOP = 2u,
    ROOM_DO_SAMPLE = 4u, /* play `sample` */
    ROOM_DO_MODE = 8u,   /* full reset into `mode` first */
    ROOM_DO_GAME = 16u,  /* another game: its SFX.PAK, Streamed */
    ROOM_DO_LEAVE = 32u,
};

typedef struct {
    room_song_t songs[ROOM_SONGS];
    sat_sound_track_t tracks[ROOM_SONGS]; /* as sat_sound_provider_t wants them */
    room_game_t games[ROOM_GAMES];
    uint8_t game_count;
    uint8_t game;     /* into games[] */
    uint8_t song;     /* the one chosen, within the game */
    uint8_t playing;  /* the one started last, or ROOM_NONE */
    uint8_t sample, sample_count;
    uint8_t mode;     /* sat_audio_mode_t */
    uint8_t state;    /* room_state_t */
    uint32_t frames;  /* since the start was asked for (STARTING), or of driver time (Synthesized) */
    uint32_t seconds; /* of the song */
    uint32_t loops;   /* times it has gone back to its loop's start */
    const char *message; /* until the next press; NULL none */
} room_t;

/* The lists; `catalog` NULL when SNDROOM.PAK is missing (songs then show their
 * file names). The room opens when game_count is not 0. */
void room_init(room_t *r, const uint8_t *manifest, uint32_t size, const sat_spak_t *catalog);
/* One frame's new presses (raw SAT_BTN_* of both ports): ROOM_DO_* bits. */
unsigned room_step(room_t *r, uint16_t pressed);

/* What came of it. `started`: the call that starts the song succeeded. */
void room_started(room_t *r, bool started);
/* Once a frame after the sound's work. Streamed: the stream's state and the
 * sound CPU's counters. Synthesized: a frame of the driver. True when a song
 * that never started must be stopped (it is reported and the room goes on). */
bool room_frame(room_t *r, sat_audio_bgm_state_t state, const sat_audio_status_t *st);

/* A song's error counters into the totals, before the next song clears them. The
 * sound CPU's (Streamed) count from the song's start; the driver's register queue's
 * (Synthesized) from the mode's, over all its songs. */
typedef struct {
    uint32_t cd_errors, starves, slips;
    uint32_t last_starves, last_slips; /* Synthesized: what the totals hold already */
} room_errors_t;
void room_note(room_errors_t *e, const sat_audio_status_t *st, bool synthesized);

const room_song_t *room_song(const room_t *r, unsigned song);
const char *room_title(const room_t *r, unsigned song);
const char *room_composer(const room_song_t *s);

/* A slot's sample into a left and a right sum, by its SCSP mix word (register
 * 0x16: DISDL bits 13-15, DIPAN bits 8-12). */
void room_mix(uint16_t mix, int32_t sample, int32_t sum[2]);
/* A meter's lit segments for a peak: 3 dB each, 0-ROOM_SEGMENTS. */
#define ROOM_SEGMENTS 14u
unsigned room_segments(int32_t peak);

#endif
