#ifndef BOOT_HANDOFF_H
#define BOOT_HANDOFF_H

/*
 * Multi-executable handoff (master plan §3.1). Every executable links at
 * 0x06004000; the state that survives a switch lives in Low WRAM, whose
 * layout (§3.2) is fixed and may be written as constants. High WRAM
 * regions never are: they are .bss arrays placed by the linker.
 */

#include <stddef.h>
#include <stdint.h>

#include "sat_crc32.h"

/* Low WRAM map (§3.2). Physical addresses; OR 0x20000000 for cache-through. */
#define SAT_LOW_STAGE_ADDR    0x00250000UL /* stage-pack region, staging of the next image */
#define SAT_LOW_STAGE_SIZE    (508UL * 1024UL)
#define SAT_LOW_STREAM_ADDR   0x002CF000UL /* CD ADPCM stream prefetch ring (§3.2) */
#define SAT_LOW_STREAM_SIZE   (128UL * 1024UL)
#define SAT_LOW_BUP_LIB_ADDR  0x002EF000UL /* BIOS Backup RAM library area (§6.3) */
#define SAT_LOW_BUP_LIB_SIZE  (16UL * 1024UL)
#define SAT_LOW_BUP_WORK_ADDR 0x002F3000UL /* BIOS Backup RAM work area */
#define SAT_LOW_BUP_WORK_SIZE (8UL * 1024UL)
#define SAT_LOW_SCRATCH_ADDR  0x002F5000UL /* load / decompression scratch */
#define SAT_LOW_SCRATCH_SIZE  (36UL * 1024UL)
#define SAT_LOW_DIAG_ADDR     0x202FE000UL /* test evidence (sat_diag_t), cache-through */
#define SAT_LOW_STUB_STACK    0x002FEE00UL /* exec_switch_stub's stack top */
#define SAT_UNCACHED          0x20000000UL

#define SAT_EXEC_MAX_BYTES    (400UL * 1024UL) /* §3.2 executable cap; SoR3 has its own: */
/* SoR3's image alone is staged from the start of Low WRAM up to the stream ring (M4.2a). */
#define SAT_SOR3_STAGE_ADDR   0x00200000UL
#define SAT_SOR3_MAX_BYTES    (SAT_LOW_STREAM_ADDR - SAT_SOR3_STAGE_ADDR) /* 847,872: whole sectors */
#define SAT_EXEC_LOAD_ADDR    0x06004000UL     /* IP_1ST_READ_ADDR */

#define BOOT_HANDOFF_MAGIC   0x534A414Du /* "SJAM" */
#define BOOT_HANDOFF_VERSION 1u
#define BOOT_HANDOFF_ADDR    0x202FEF00UL /* Cache-through Low WRAM */
#define EXEC_STUB_ADDR       0x002FF000UL /* Top 4 KiB of Low WRAM */

typedef enum {
    EXEC_TARGET_LAUNCHER = 0,
    EXEC_TARGET_SOR1     = 1,
    EXEC_TARGET_SOR2     = 2,
    EXEC_TARGET_SOR3     = 3,
    EXEC_TARGET_COUNT    = 4,
} exec_target_t;

typedef struct {
    uint32_t fad;        /* CD Frame Address (LBA + 150) */
    uint32_t byte_size;  /* Exact executable byte count */
    uint32_t crc32;      /* Expected CRC-32 of the file, copied from MANIFEST.BIN at each launcher boot */
} exec_file_loc_t;

typedef struct {
    uint32_t magic;              /* BOOT_HANDOFF_MAGIC ("SJAM") */
    uint16_t version;            /* 1 */
    uint8_t  target;             /* exec_target_t to boot next */
    uint8_t  edition_id;         /* e.g. ED_SOR2_USA, ED_SOR2_JP, ED_SOR3_JP */
    uint8_t  audio_mode;         /* 0 = Streamed ADPCM (default), 1 = Live Synth */
    uint8_t  sprite_mode;        /* 0 = Smooth Saturn (default), 1 = Original 20/line */
    uint8_t  video_hz;           /* 0 = 60 Hz NTSC (default), 1 = 50 Hz PAL timing */
    uint8_t  pad_profile[2];     /* Per-port: 0 = 6-Btn QoL (default), 1 = Classic 3-Btn */
    uint8_t  btn_map[2][8];      /* Per-port custom Saturn->Action mapping */
    uint8_t  start_stage;        /* 0 = Normal Title boot; 1..8 = Unlocked Stage Select */
    uint8_t  last_shelf_cursor;  /* Restores highlighted box when returning to shelf */
    uint8_t  extram_mb;          /* Detected at boot: 0, 1, or 4 (0x5C -> 4 MiB) */
    uint8_t  reserved[6];
    exec_file_loc_t bins[4];     /* Cached locations for LAUNCHER, SOR1, SOR2, SOR3 */
    uint32_t crc32;              /* CRC-32 over bytes [0 .. offsetof(crc32)-1] */
} boot_handoff_t;

_Static_assert(sizeof(boot_handoff_t) == 92, "boot_handoff_t is 92 bytes (§3.1)");
_Static_assert(offsetof(boot_handoff_t, bins) == 40, "two padding bytes precede bins");
_Static_assert(offsetof(boot_handoff_t, crc32) == 88, "crc32 is the last word");

/* Padding bytes are covered by the CRC: build the struct from a zeroed one. */
static inline uint32_t
boot_handoff_crc(const boot_handoff_t *h)
{
    return sat_crc32(h, offsetof(boot_handoff_t, crc32));
}

static inline void
boot_handoff_seal(boot_handoff_t *h)
{
    h->crc32 = boot_handoff_crc(h);
}

static inline int
boot_handoff_valid(const boot_handoff_t *h)
{
    return h->magic == BOOT_HANDOFF_MAGIC && h->version == BOOT_HANDOFF_VERSION &&
        h->target < EXEC_TARGET_COUNT && h->crc32 == boot_handoff_crc(h);
}

#endif
