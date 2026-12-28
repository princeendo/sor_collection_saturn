#ifndef SAT_BUP_H
#define SAT_BUP_H

/*
 * Saturn internal Backup RAM save `SOR_COLL_01` (master plan §6.3) through
 * the BIOS Backup RAM library, called directly: Yaul 1.0.0 has no Backup RAM
 * API. Nothing else in Backup RAM is ever written, deleted or formatted: a
 * missing, unformatted or full device means the session runs unsaved, with
 * a warning. A record that fails its CRC loads defaults.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SAT_BUP_FILENAME "SOR_COLL_01"
#define SAT_BUP_COMMENT  "SOR JAM"
#define SAT_SAVE_MAGIC   0x534A5356u /* "SJSV" */
#define SAT_SAVE_VERSION 2u
#define SAT_SAVE_EDITIONS 8u /* v2: every edition id; v1 had ids 0-6 */
#define SAT_SAVE_V1_EDITIONS 7u
#define SAT_SAVE_GAMES    3u
#define SAT_SAVE_SOR2_ROWS 160u /* SoR2's own table at $FFFD30, verbatim (M2.3-user) */

/* Editions (boot_handoff_t.edition_id). */
enum {
    ED_SOR1_USA = 0, ED_SOR1_JP = 1, ED_SOR2_USA = 2, ED_SOR2_JP = 3,
    ED_SOR3_USA = 4, ED_SOR3_JP = 5, ED_SOR3_EU = 6, ED_SOR2_EU = 7,
};
#define SAT_EDITIONS 8u

_Static_assert(SAT_SAVE_EDITIONS == SAT_EDITIONS, "v2 has tables for every edition");

typedef struct {
    uint32_t score;
    uint8_t initials[4];
} sat_save_score_t;

/* SoR2's verbatim table for an edition: 0 USA, 1 JP, 2 EU. */
#define SAT_SAVE_SOR2_INDEX(edition) ((edition) == ED_SOR2_JP ? 1u : (edition) == ED_SOR2_EU ? 2u : 0u)

/* Version 2 record: 1,280 bytes, payload + CRC-32 within 1,536 (§6.3). */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t size;                                  /* sizeof(sat_save_t) */
    uint8_t audio_mode;                             /* 1. global defaults */
    uint8_t sprite_mode;
    uint8_t video_hz;                               /* bit e: edition e runs at the timing that is not its default (M1.2) */
    uint8_t last_shelf_cursor;
    uint8_t last_edition[SAT_SAVE_GAMES];
    uint8_t pad_profile[SAT_SAVE_GAMES][2];         /* 2. per-port controls per game */
    uint8_t btn_map[SAT_SAVE_GAMES][2][8];
    uint8_t menu_music_off;                         /* 1: the shelf is silent (M1.3-polish; 0 in older records) */
    sat_save_score_t scores[SAT_SAVE_EDITIONS][10]; /* 3. top-10 per edition (SoR1, SoR3) */
    uint8_t highest_stage[SAT_SAVE_EDITIONS][8];    /* 4. per (edition, character) */
    uint32_t sessions;                              /* games launched */
    uint8_t sor2_rows[3][SAT_SAVE_SOR2_ROWS];       /* SoR2's table per edition; all 0 = none yet */
    uint8_t start_stage[SAT_SAVE_EDITIONS];         /* the launch card's last choice, 0 the title (M1.2; 0 in older v2 records) */
    uint8_t reserved[8];
    uint32_t crc32;                                 /* over every byte before it */
} sat_save_t;

_Static_assert(sizeof(sat_save_t) == 1280, "sat_save_t v2 is 1,280 bytes");
_Static_assert(sizeof(sat_save_t) <= 1536 + 4, "payload <= 1,536 bytes + CRC (§6.3)");

/* Version 1 record (M0.2): 1,024 bytes. Read only, to migrate it. */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t size;                                  /* sizeof(sat_save_t) */
    uint8_t audio_mode;                             /* 1. global defaults */
    uint8_t sprite_mode;
    uint8_t video_hz;
    uint8_t last_shelf_cursor;
    uint8_t last_edition[SAT_SAVE_GAMES];
    uint8_t pad_profile[SAT_SAVE_GAMES][2];         /* 2. per-port controls per game */
    uint8_t btn_map[SAT_SAVE_GAMES][2][8];
    uint8_t reserved0;
    sat_save_score_t scores[SAT_SAVE_V1_EDITIONS][10];
    uint8_t highest_stage[SAT_SAVE_V1_EDITIONS][8];
    uint32_t sessions;
    uint8_t reserved[328];
    uint32_t crc32;
} sat_save_v1_t;

_Static_assert(sizeof(sat_save_v1_t) == 1024, "sat_save_v1_t is 1,024 bytes");
_Static_assert(offsetof(sat_save_t, scores) == offsetof(sat_save_v1_t, scores), "v1 and v2 share the head");

typedef enum {
    SAT_BUP_OK = 0,
    SAT_BUP_NO_DEVICE,   /* BIOS init or status failed */
    SAT_BUP_UNFORMATTED,
    SAT_BUP_FULL,        /* not enough free blocks for a new SOR_COLL_01 */
    SAT_BUP_IO_ERROR,    /* write or verify returned an error */
} sat_bup_status_t;

/* Evidence of what the BIOS library did (the §6.3 Leads); see sat_diag.h. */
typedef struct {
    uint32_t init_vector, vector_table, lib_used, work_used, guard_changed;
    int32_t stat_rc;
    uint32_t total_size, total_blocks, block_size, free_size, free_blocks, fit_count;
    uint32_t files;
    bool found, comment_ok;
    uint32_t record_blocks, record_size;
} sat_bup_report_t;

/* Initialise the library and inspect the device. Returns whether saving is
 * possible this session (SOR_COLL_01 present, or room for it).
 *
 * Call it before sat_video_init / sat_video_text_init: in Mednafen an
 * executable's first BUP_Init right after dbgio's font load faults in the
 * BIOS ROM decompressor after an executable switch (M0.2, research log). */
sat_bup_status_t sat_bup_init(sat_bup_report_t *report);
sat_bup_status_t sat_bup_status(void);
/* Load SOR_COLL_01; on absence or a bad CRC fill defaults. Returns the BIOS
 * read result (0 = read and valid, negative = defaults used). */
int32_t sat_bup_load(sat_save_t *save);
/* Seal and write SOR_COLL_01 if the session may save; verify it. Returns 0,
 * or the BIOS error, or -1 when the session runs unsaved. */
int32_t sat_bup_save(sat_save_t *save, int32_t *verify_rc);
/* Pure (sat_save.c, host-tested). */
void sat_save_defaults(sat_save_t *save);
/* Check a record read from Backup RAM: 0 a valid v2, 1 a valid v1 moved
 * into v2, negative (defaults filled) otherwise. */
int32_t sat_save_from_record(sat_save_t *save, const void *record);
/* Re-read the directory: block count and size the BIOS reports for SOR_COLL_01. */
bool sat_bup_record_info(uint32_t *blocks, uint32_t *size, uint32_t *files);

#ifdef SAT_BUP_SEED
/* Test images only: write a foreign title's file through the BIOS. */
int32_t sat_bup_seed_write(const char *name, const char *comment, const void *data, uint32_t size);
#endif

#endif
