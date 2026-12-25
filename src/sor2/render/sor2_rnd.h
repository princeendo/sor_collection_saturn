#ifndef SOR2_RND_H
#define SOR2_RND_H

/*
 * SoR2's Saturn renderer (M2.2b; design: docs/superpowers/specs/
 * 2026-12-02-sor2-saturn-renderer-design.md, approach 1). It takes the VDP
 * port decoder's events (sor2_vdp_port.h) and drives VDP1 and VDP2
 * directly: no Genesis VDP is emulated, no Genesis picture is drawn.
 *
 * - Tiles: Genesis 4-bit cells are the Saturn's 4-bit cell format. A tile
 *   written outside the tables goes, at the next commit, to VDP2 character
 *   memory (one copy per bank, B0 and B1, written in the VBlank through
 *   sat_video_queue) and to the VDP1 character store the next command
 *   table uses (two stores, as the hybrid port's EXP-0064 scheme; one with SOR1_RENDER).
 * - Planes: plane A on NBG0, plane B on NBG1, the window on NBG2, and plane
 *   B again on NBG3 (the same map as NBG1), all 16-colour cells with
 *   2-word pattern names and per-character special priority (the Genesis
 *   priority bit is the priority number's lowest bit). VDP2 rectangle
 *   windows hide NBG0 and NBG1 inside the Genesis window region and show
 *   NBG2 and NBG3 only there, so the window replaces plane A and wins ties
 *   with plane B as on the Genesis (NBG2 over NBG3 at equal priority).
 *   Every map has two copies in VDP2 memory: a frame writes the copy not
 *   shown (its own changes and the last frame's), and the copy registers
 *   switch at the commit.
 * - Priorities: all four NBGs at 2 (3 with the bit), sprites at 2 (low) or
 *   4 (high). At equal priority the VDP2 draws sprites over NBG0 over NBG1
 *   over NBG2 over NBG3, which gives the Genesis order: B low, A low,
 *   sprites low, B high, A high, sprites high.
 * - Scroll: horizontal mode 0 and vertical full-screen mode in the scroll
 *   registers; modes 1-3 through VDP2 line scroll tables (sor2_draw), two
 *   copies, switched at the commit.
 * - Sprites: the sprite table into VDP1 normal-sprite commands
 *   (sor2_draw_sprites), every sprite shown (no 20-a-line limit).
 * - CRAM: 64 colours, 3-bit channels to 5-bit (k_3to5), queued for the
 *   VBlank; the backdrop from register 7.
 *
 * Everything a frame changes shows at the VBlank after sor2_rnd_commit:
 * VDP2 registers through vdp2_sync, VRAM and CRAM through sat_video's
 * queue, the VDP1 command list through sat_video_commit. Work per frame
 * follows what changed: the events compare against a 64 KiB copy of the
 * Genesis VRAM (the only Genesis state kept) and mark tiles, map cells and
 * tables; a register change that moves a table rebuilds from that copy.
 *
 * - Column scroll (register 11 bit 2): plane A's 2-cell columns through
 *   the NBG0 vertical cell scroll table (only Stage 3's ship uses it).
 *
 * Not drawn (counted in stats.unsupported): H32, planes 128 cells wide
 * (SOR1_RENDER draws them), shadow/highlight, interlace. Not drawn and not
 * counted: rows 64 to 127 of a plane 128 cells high; in a line scroll mode
 * the window region's plane B uses line 0's scroll.
 *
 * SOR2_RND_MUTANT (picture-check failure cases only, never in a build):
 *   1  plane A's priority bit is dropped (every plane A cell low)
 *   2  plane cells take the next palette line
 */

#include <stdbool.h>
#include <stdint.h>

#include "sor2_vdp_port.h"

typedef struct {
    uint32_t frames;        /* sor2_rnd_build calls */
    uint32_t tiles;         /* tiles uploaded (each to VDP2 and a VDP1 store) */
    uint32_t tiles_v1;      /* tile copies to VDP1 stores, catch-up included */
    uint32_t map_cells;     /* map cells written, both copies */
    uint32_t map_rebuilds;  /* whole map copies rebuilt */
    uint32_t colors;        /* colours converted */
    uint32_t sprite_builds; /* command lists built */
    uint32_t sprite_cmds;   /* commands in the last list (sprites only) */
    uint32_t scroll_lines;  /* line scroll table values written */
    uint32_t queued_bytes;  /* VDP2 VRAM and CRAM bytes queued for the VBlank */
    uint32_t direct_bytes;  /* the same written at once: the queue was full */
    uint32_t event_bytes;   /* VRAM bytes the events brought */
    uint32_t v1_waits;      /* a VDP1 store was still being drawn */
    uint32_t unsupported;   /* frames using something not drawn (see above) */
    uint32_t cost;          /* this frame: 32-bit words converted or written */
    uint32_t tile_ticks;    /* this frame: build_tiles in FRT ticks (VDP2 queue and VDP1 store copies) */
    uint32_t map_ticks;     /* this frame: build_maps in FRT ticks */
    uint32_t vram_events;   /* VRAM events from the decoder */
    uint32_t display;       /* the last build's display bit (register 1 bit 6) */
} sor2_rnd_stats_t;

/* After sat_video_init: VDP2 layout, cycle patterns, priorities, windows,
 * VDP1 command list head. Leaves the renderer reset. */
void sor2_rnd_init(void);

/* Forget everything: the next build converts all from the events that
 * follow (as at power on: registers and memory zero). */
void sor2_rnd_reset(void);

/* The decoder's sink (sor2_vdp_port_init). */
const sor2_vdp_sink_t *sor2_rnd_sink(void);

/* Convert what the frame's events changed; nothing shows until
 * sor2_rnd_commit. */
void sor2_rnd_build(void);

/* Hand the frame to the VDPs (sat_video_commit) and wait for the VBlank
 * that shows it. */
void sor2_rnd_commit(void);

const sor2_rnd_stats_t *sor2_rnd_stats(void);
/* The last build's picture is dark: display off or every colour black. */
bool sor2_rnd_dark(void);

/* Display: Original (true; boot_handoff_t.sprite_mode 1) or Smooth. */
void sor2_rnd_set_original(bool on);

/* The pause menu: `n` rows of `lines` (A-U letters used by the menu, 1, 2,
 * space), `selected` marked; drawn over everything from the next commit
 * until n is 0. The strings must live until then. */
void sor2_rnd_text(const char *const lines[], unsigned n, unsigned selected);

#endif
