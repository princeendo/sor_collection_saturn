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
/* The FRT count when the last present began converting, after any wait for
 * the frame before it to be committed (EXP-0087). */
extern volatile uint16_t saturn_video_convert_start_frt;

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
/* The last frame digest's parts on their own: sprite commands, colors,
 * maps and line scroll, and (not in the digest itself) the scroll
 * registers (EXP-0098). */
extern uint32_t saturn_video_frame_parts[4];
uint32_t saturn_video_tile_mismatches(const md_vdp_t *vdp);

#ifdef PORT_SLAVE_SPRITES
/*
 * EXP-0081: who builds the VDP1 sprite command list, chosen once at boot
 * (MODE.BIN on the disc) so that one executable serves all three:
 *
 * - A: the master builds it; the slave SH-2 is stopped with SSHOFF.
 * - B: the master builds it; the slave runs with its cache on, idle in
 *   Yaul's polling loop (an on-chip register), and is never given a job.
 * - C: the master publishes the job after the tile upload, converts the
 *   planes and scroll, then waits for the slave's list before the VDP1
 *   hand-over.
 */
/* E (diagnostic): as B, but each rebuild first publishes an empty job and
 * waits for it at once (the round trip); odd jobs spin 256 slave ticks. */
enum { SV_SLAVE_A = 'A', SV_SLAVE_B = 'B', SV_SLAVE_C = 'C', SV_SLAVE_E = 'E' };
void saturn_video_slave_mode_set(uint8_t mode);
/* The slave's entry (cpu_dual_slave_set): Yaul's polling loop calls it on
 * each cpu_dual_slave_notify. Runs a published job, if any. */
void saturn_video_slave_entry(void);
/* 0x51A7E000 | executor once the slave has run the entry (cache-through). */
uint32_t saturn_video_slave_signature(void);

/* Counts since boot (master FRT/128 ticks unless noted). */
typedef struct {
    uint32_t presents_shown; /* presents with the display on */
    uint32_t rebuilds;       /* lists built (A/B: master; C: jobs joined) */
    uint32_t retargets;      /* lists moved to the other tile store */
    uint32_t reuses;         /* lists kept as they were */
    uint32_t display_off;    /* presents with the display off */
    uint32_t cmds;           /* commands in the rebuilt lists */
    uint32_t build_ticks;    /* A/B: the master's builds; C: the slave's (its FRT/128) */
    uint32_t build_max;
    uint32_t plane_ticks;    /* plane and scroll conversion after the stale decision */
    uint32_t overlap_ticks;  /* A/B: sum of min(build, planes) over rebuilds */
    uint32_t publish_ticks;  /* C: descriptor and notify */
    uint32_t join_ticks;     /* C: waiting for the slave after the planes */
    uint32_t join_max;
    uint32_t join_zero;      /* C: joins that found the list finished */
    uint32_t jobs_done;      /* C: the slave's own count (cache-through) */
    uint32_t dma_busy;       /* C: SCU DMA still active when a job was published */
    uint32_t v1seq;          /* verify builds: digest of the VDP1 table as transferred */
    uint32_t rt0_ticks;      /* E: round trips of empty jobs */
    uint32_t rt0_n;
    uint32_t rt1_ticks;      /* E: round trips of jobs spinning 256 slave ticks */
    uint32_t rt1_n;
} saturn_video_slave_stats_t;
extern saturn_video_slave_stats_t saturn_video_slave_stats;
/* The last present's build ticks and planes (A/B) or join (C) ticks; 0xFFFF
 * when it built nothing. */
extern uint16_t saturn_video_last_build;
extern uint16_t saturn_video_last_wait;
#endif

#endif /* SATURN_PORT_VIDEO_H */
