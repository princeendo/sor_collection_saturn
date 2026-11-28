#ifndef SATURN_PORT_VIDEO_H
#define SATURN_PORT_VIDEO_H

#include "md_vdp.h"

/*
 * Low WRAM the conversion keeps for itself: a mirror of the guest VRAM's
 * map ranges as last converted (EXP-0064). Programs keep their own Low WRAM use clear of it.
 */
#ifdef PORT_VRAM_HIGH
/* With the guest VRAM in High WRAM (EXP-0069) the mirror takes its old place,
 * so the cold translated code can have the rest of Low WRAM in one piece. */
#define SATURN_VIDEO_SHADOW_ADDR 0x00200000UL
#else
#define SATURN_VIDEO_SHADOW_ADDR 0x00270000UL
#endif
#define SATURN_VIDEO_SHADOW_SIZE 0x00010000UL

void saturn_video_init(void);
#ifdef BENCH_CCR_MATRIX
/*
 * Return the conversion to the state saturn_video_init leaves, for a guest
 * system restarted from power-on (main.c's cache matrix): blank tile stores,
 * display off, everything converted anew at the next present. Call it with
 * no presentation pending.
 */
void saturn_video_reset(void);
#endif
/*
 * saturn_video_present converts the guest display and asks the VDPs to take
 * it at the next VBlank; saturn_video_wait blocks until they have.
 * saturn_video_sync does both. Do not present again before a VBlank has
 * passed or saturn_video_wait has returned (EXP-0025).
 *
 * The conversion writes only what the VDPs are not reading: the VDP1 tile
 * store and plane map copy not in use, and queues for map entries, tiles,
 * colors and the backdrop, which saturn_video_vblank_in writes. Call it from the VBlank-in
 * callback (vdp_sync_vblank_in_set) of every program that presents
 * (EXP-0064).
 */
void saturn_video_present(md_vdp_t *vdp);
void saturn_video_wait(void);
void saturn_video_sync(md_vdp_t *vdp);
void saturn_video_vblank_in(void);

#ifdef PORT_BENCH
/*
 * When the conversions ran against the display, for console runs where
 * the emulator's timing does not apply (EXP-0064). Counts since boot.
 */
typedef struct {
    uint32_t presents;     /* conversions */
    uint32_t in_display;   /* started or ended outside the VBlank, or crossed one */
    uint32_t crossed;      /* a VBlank-in passed during the conversion */
    uint32_t v1_busy;      /* VDP1 still drawing at the command table hand-over */
    uint32_t v1_waits;     /* tile store writes that waited for the VDP1 */
    uint32_t late_commits; /* conversions that found the last one uncommitted */
    uint32_t staged;       /* tiles whose VDP2 copies were written in the VBlank */
    uint32_t stage_over;   /* tiles written at once: the queue was full */
    uint32_t map_staged;   /* map entry writes made in the VBlank */
    uint32_t map_over;     /* frames with more map changes than the queue holds */
    uint32_t map_flips;    /* full map rewrites into the copy not shown */
    uint32_t commit_spill; /* VBlank commits that ran into the display */
    uint32_t up_lines;     /* sum of the VDP2 line counter at conversion start */
    uint32_t ho_lines;     /* sum of the line counter at the hand-over */
} saturn_video_stats_t;
extern saturn_video_stats_t saturn_video_stats;
#endif

/* FRT count when the last sync finished converting, before display waits. */
extern volatile uint16_t saturn_video_convert_end_frt;

/* FNV-1a digest of the shown VDP2 maps and line-scroll tables (EXP-0022). */
uint32_t saturn_video_digest(void);

/*
 * Checks for benchmark builds (EXP-0025). saturn_video_frame_digest folds
 * what the last sync produced (sprite command list, maps, line-scroll
 * tables, colors) into a running digest: an incremental build and a
 * SATURN_VIDEO_FULL_SYNC build that agree on it converted every frame
 * alike. The command list is digested as if it used the first VDP1 tile
 * store, so the digest does not depend on how often the stores were
 * switched. saturn_video_tile_mismatches counts 32-bit words of the VDP2
 * tile stores and the newest VDP1 store that differ from the guest VRAM.
 */
uint32_t saturn_video_frame_digest(uint32_t digest);
uint32_t saturn_video_tile_mismatches(const md_vdp_t *vdp);

#endif /* SATURN_PORT_VIDEO_H */
