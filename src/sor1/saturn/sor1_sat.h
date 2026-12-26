#ifndef SOR1_SAT_H
#define SOR1_SAT_H

/*
 * SoR1's Saturn platform layer (M3.3-slice). It uses SoR2's renderer
 * (src/sor2/render, fed by the VDP port decoder, so nothing in it is SoR2's
 * game), device answers (sor2_sat_io.c) and probe layout (sor2_sat.h, so that
 * tools/saturn/sor2_slice_run.sh and sor2_slice_probe.py read SOR1.BIN too).
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_bup.h"
#include "sat_sound_provider.h"

/* --- packs (sor1_sat_load.c, M3.3-load) --- */

enum { SOR1_PACK_CORE, SOR1_PACK_PLAYERS, SOR1_PACK_ART, SOR1_PACK_SFX, SOR1_PACKS };
typedef enum {
    SOR1_PACK_GOOD,
    SOR1_PACK_MISSING,
    SOR1_PACK_TOO_LARGE, /* for the memory it goes to */
    SOR1_PACK_UNREAD,    /* the CD block gave an error */
    SOR1_PACK_DAMAGED,   /* a wrong header, index or CRC; for SFX.PAK, which sat_audio reads, an error of the CD block too */
} sor1_pack_fault_t;

typedef struct {
    uint32_t packs, bytes;     /* read at boot */
    uint32_t reads_at_boot;    /* of the disc, directories included */
    uint32_t reads_after_boot; /* those that were not the music's */
    uint32_t sound_tries;      /* the sound CPU's handshake attempts */
    sor1_pack_fault_t fault;   /* why sor1_sat_load gave up, and on what */
    unsigned pack;
    const char *name;
    uint32_t size, room;
} sor1_sat_load_t;

/* Read and check all four packs: the first three to `at` (whole sectors, at most `room`
 * bytes), SFX.PAK to Sound RAM, which starts Streamed mode. False: see `fault`. */
bool sor1_sat_load(uint8_t *const at[SOR1_PACK_SFX], const uint32_t room[SOR1_PACK_SFX]);
/* Boot is over: from now on a read that is not the music's is counted. */
void sor1_sat_load_done(void);
const sor1_sat_load_t *sor1_sat_load_stats(void);
/* A read of the disc starts at `fad` (0: a directory). */
void sor1_sat_load_note_read(uint32_t fad);
/* The platform's: make what the CD block wrote visible to the CPU. */
void sor1_sat_load_sync(void);

/* --- sound (sor1_sat_sound.c) --- */

enum { SOR1_FIRST_SONG = 0x81, SOR1_LAST_SONG = 0x91 };
const char *sor1_sat_song_path(uint8_t song); /* "AUDIO/S1_xx.ADP", until the next call */

/* The frame's sound, outside the logic fiber. While the sprites plot (sat_video.c's
 * SAT_VIDEO_WHILE_PLOTTING): the driver's frame that the VBlank handler asked for, and the
 * stream. After the commit: the driver's writes to the SCSP, and a change of mode. */
void sor1_sat_sound_work(void);
void sor1_sat_sound_frame(void);
/* The other audio mode from the next sor1_sat_sound_frame on, with the full sound reset. */
void sor1_sat_sound_switch(void);
/* The game ends here (the shelf, the halt screen): the stream stops and every held note with it. */
void sor1_sat_sound_end(void);
/* One frame of the driver (sor1_snd.h) through this layer: the Sound Room's too. */
void sor1_sat_sound_tick(void);
extern const sat_sound_provider_t g_sor1_sound_provider; /* sor1_sat_provider.c */

typedef struct {
    uint32_t music;         /* requests whose stream started playing */
    uint32_t music_missing; /* whose stream did not */
    uint32_t samples;       /* effects' samples keyed on the voice slot (Streamed) */
    uint32_t starves;       /* over all songs: sat_audio counts one song */
    uint32_t cd_errors;     /* the same */
    uint32_t switches, switch_failures; /* of the mode: no handshake, or a wrong SFX.PAK bank */
    uint32_t switch_bank_crc, switch_pak_crc;
    uint16_t work_ticks;    /* the last sor1_sat_sound_work */
} sor1_sat_sound_stats_t;
const sor1_sat_sound_stats_t *sor1_sat_sound_stats(void);

/* --- controls, pause and saves (sor1_sat_user.c, M3.3-user) --- */

/* A port's raw buttons as the three-button pad's actions (sat_pad.h). */
uint16_t sor1_user_actions(uint16_t raw, uint8_t profile, const uint8_t btn_map[8]);
/* The game's own pause is on; the menu over it is sor2_sat_pause.c's. */
bool sor1_user_paused(void);
/* Give the menu's Resume to a port that the game listens to. */
void sor1_user_resume(uint16_t actions[2]);

/* After the first frame, whose cold start wrote the cartridge's best scores: the saved ones,
 * if there are any. A row is the save's score, three letters, and a byte of the stage
 * reached (high half) and the level (low half). */
void sor1_user_start(sat_save_t *save, uint8_t edition);
/* After each later frame: the launch card's start stage (2-8) for a new game, and the highest
 * stage of each character. True at a change of mode, out of play, when `save` has changed: a
 * write to Backup RAM takes frames. */
bool sor1_user_frame(sat_save_t *save, uint8_t edition, uint8_t start_stage);
/* True once if `save` has changed since it was last written; for the return to the shelf. */
bool sor1_user_changed(sat_save_t *save, uint8_t edition);

#endif
