#ifndef SAT_VIDEO_H
#define SAT_VIDEO_H

/*
 * VDP1/VDP2 core (master plan §3.2, rule 6): 320x224 non-interlaced mode
 * set, and the atomic VBlank commit. A frame's VDP2 VRAM/CRAM writes are
 * queued with sat_video_queue() and written inside the next VBlank-in after
 * sat_video_commit(), when Yaul also latches the VDP2 registers; the VDP1
 * command list is handed over at the same commit. Derived from the retained
 * saturn/port/saturn_video.c (EXP-0064); the game renderers add their
 * screens on top (M2.3).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <yaul.h>

#define SAT_VIDEO_WIDTH  320
#define SAT_VIDEO_HEIGHT 224
#define SAT_VIDEO_QUEUE  128 /* VBlank writes a frame */

/* When something happened: the VBlank-in count then and VDP2 VCNT (the
 * scanline). */
typedef struct {
    uint32_t vblank;
    uint16_t vcnt;
} sat_video_mark_t;
#define SAT_VIDEO_V1_ENDS 4u

typedef struct {
    uint32_t vblank_in;   /* VBlank-in interrupts since init */
    uint32_t commits;
    uint32_t queue_spill; /* frames whose queue was still being written after VBlank */
    uint32_t queue_full;  /* sat_video_queue calls refused */
    uint32_t commit_ticks; /* free-running timer ticks of the last VBlank's queued writes */
#ifndef SOR_GAME_ID /* the launcher only: the games' binaries stay as verified */
    uint32_t wait_ticks;  /* ... that the last sat_video_commit waited: for the VDP1's frame change and for the VBlank */
#endif
    uint32_t v1_ends;     /* VDP1 sprite draw end interrupts (plots ended) */
    sat_video_mark_t v1_end[SAT_VIDEO_V1_ENDS]; /* plot end k (from 1) at [k % SAT_VIDEO_V1_ENDS] */
    uint16_t vin_vcnt;    /* VDP2 VCNT in the last VBlank-in callback */
    uint32_t v1_dropped;  /* lists not plotted: the last plot had not ended by the VBlank-in before the commit */
#if defined(SOR_GAME_ID) && SOR_GAME_ID == 1
    uint32_t blanked;     /* commits too long for a VBlank, written with the display off */
#endif
} sat_video_stats_t;

void sat_video_init(void);
/* Queue a copy into VDP2 VRAM or CRAM for the next commit (multiple of 2
 * bytes). The source must stay valid until the commit is written. */
bool sat_video_queue(volatile void *dst, const void *src, size_t size);
/* Hand the frame to the VDPs and wait for the VBlank that shows it. `cmdts`
 * may be NULL (keep the VDP1 list as it is). */
void sat_video_commit(const vdp1_cmdt_t *cmdts, uint16_t count);
/*
 * Plot each committed VDP1 list at once (Yaul's variable interval: PTMR 1
 * at the commit, the frame buffers changed at the VBlank-out after the
 * plot has ended), so the sprites show from the same VBlank as the VDP2
 * state committed with them (rule 3). The default (interval 0) plots a
 * list from the frame change after the next VBlank: a frame later. In
 * this mode a NULL `cmdts` keeps the shown frame buffer.
 */
void sat_video_vdp1_at_commit(void);
/* A committed VDP1 list is still being plotted (the VDP1 reads its
 * textures). */
bool sat_video_vdp1_plotting(void);
/* The VBlank-in handler, for one that does more (sat_loading.c). */
void sat_video_on_vblank_in(void *context);
/* VBlank count without committing anything. */
void sat_video_wait_vblank(void);
const sat_video_stats_t *sat_video_stats(void);

/* Text console (Yaul dbgio font, the executable's own .rodata). */
void sat_video_text_init(void);
/* The console, also when a renderer or the loading screen had VDP1 and VDP2: its layout, cycle
 * patterns, maps and priorities would hide the text (A15). */
void sat_video_text_again(void);
/* VDP2's registers as the first sat_video_init left them (the launcher: its first text console). */
const vdp2_registers_t *sat_video_first_regs(void);
void sat_video_text_clear(void);
void sat_video_text_puts(const char *s);
void sat_video_text_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
/* Background colour (backdrop). */
void sat_video_backdrop(uint16_t rgb1555);

/* §3.1 step 2: VDP1 plotting stopped; and the display masked too (TVMD = 0). */
void sat_video_plot_stop(void);
void sat_video_mask(void);
void sat_video_unmask(void);

#endif
