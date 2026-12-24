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

/* The frame's sound work, outside the logic fiber: act on the music requests the
 * driver's frame took, then move the stream. */
void sor1_sat_sound_frame(void);

typedef struct {
    uint32_t music;         /* requests whose stream started playing */
    uint32_t music_missing; /* whose stream did not */
    uint32_t effects;       /* effect and sample requests: counted, not played (M3.3-audio) */
    uint32_t starves;       /* over all songs: sat_audio counts one song */
    uint32_t cd_errors;     /* the same */
} sor1_sat_sound_stats_t;
const sor1_sat_sound_stats_t *sor1_sat_sound_stats(void);

#endif
