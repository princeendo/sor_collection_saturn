#ifndef SATURN_PORT_VIDEO_H
#define SATURN_PORT_VIDEO_H

#include "md_vdp.h"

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
 */
void saturn_video_present(md_vdp_t *vdp);
void saturn_video_wait(void);
void saturn_video_sync(md_vdp_t *vdp);

/* FRT count when the last sync finished converting, before display waits. */
extern volatile uint16_t saturn_video_convert_end_frt;

/* FNV-1a digest of the VDP2 maps and line-scroll tables (EXP-0022). */
uint32_t saturn_video_digest(void);

/*
 * Checks for benchmark builds (EXP-0025). saturn_video_frame_digest folds
 * what the last sync produced (sprite command list, maps, line-scroll
 * tables, colors) into a running digest: an incremental build and a
 * SATURN_VIDEO_FULL_SYNC build that agree on it converted every frame
 * alike. saturn_video_tile_mismatches counts 32-bit words of the three tile
 * stores that differ from the guest VRAM.
 */
uint32_t saturn_video_frame_digest(uint32_t digest);
uint32_t saturn_video_tile_mismatches(const md_vdp_t *vdp);

#endif /* SATURN_PORT_VIDEO_H */
