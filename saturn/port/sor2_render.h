#ifndef SATURN_PORT_SOR2_RENDER_H
#define SATURN_PORT_SOR2_RENDER_H

/*
 * SoR2's Saturn renderer state (EXP-0098, EXP-0099): the per-frame VDP
 * tables as the renderer's own copies. The VDP take hook hands them over
 * instead of the emulated VDP storing them, so the conversion reads them
 * here, not from the guest VRAM.
 *
 * Claimed: the sprite table (register 5's base; 640 bytes in H40, 512 in
 * H32), the line scroll table (register 13's base, 1 KiB) and all of
 * VSRAM. The window follows registers 5, 12 and 13 and is recomputed only
 * when one of them changes. A run inside a claim is kept and taken; a run
 * that overlaps a claim but is not inside it keeps the overlap and is
 * declined, so the emulated VDP stores all of it too.
 *
 * The tables are kept as words in host order: on the SH-2 (big-endian, like
 * the 68000's bus) the copy is a memcpy and the readers plain loads. No
 * Yaul dependency: the host tests build it.
 */

#include <stdbool.h>
#include <stdint.h>

#include "md_vdp.h"

typedef struct {
    uint16_t sat[320];        /* sprite table words, host order (H32 uses 256) */
    uint16_t hscroll[512];    /* line scroll table words, host order */
    uint16_t vsram[40];       /* 11-bit values, as the VDP keeps them */
    uint16_t cram[64];        /* colors masked 0x0EEE */
    uint32_t cram_changed[2]; /* bit i of word i >> 5: color i changed */
    uint16_t satb, sat_bytes, hscb; /* the claimed window; sat_bytes 0: none yet */
    bool sat_changed;
    bool hs_changed;
    bool vs_changed;
} sor2_render_t;

extern sor2_render_t sor2_render;

/* Empty tables, no window, no flags set (the conversion converts
 * everything on its first frame anyway). A guest reset needs it too:
 * md_vdp_reset keeps the hook but the VDP's memory starts empty. */
void sor2_render_reset(void);

/*
 * Follow registers 5, 12 and 13: when the sprite table or line scroll
 * window moves, write the old table back to the guest VRAM and load the
 * new one from it (changed set). The take calls it; so does the conversion,
 * for a move with no VRAM write after it.
 */
void sor2_render_sync_bases(md_vdp_t *vdp);

/* md_vdp_take_fn; ctx is the md_vdp_t * the hook is set on. A
 * MD_VDP_TAKE_STORED report refreshes the copies' overlap from VRAM. */
bool sor2_render_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes);

/*
 * A VDP1 command as eight 32-bit words (big-endian on the SH-2: word k
 * holds the halfwords 2k and 2k + 1). May alias the vdp1_cmdt_t fields
 * that saturn_video.c reads back (D-087).
 */
typedef uint32_t __attribute__((__may_alias__)) rnd_word_t;

typedef struct {
    uint32_t head[32][2]; /* words 0-1 by priority << 4 | palette << 2 | vflip << 1 | hflip */
    uint32_t tail[4];     /* words 4-7, the same in every sprite command */
} rnd_sprite_words_t;

/*
 * Sprite commands from the sprite table snapshot into cmds[first..limit),
 * the Mega Drive link order back to front; returns the slot after the last
 * command written. srca_base: the VDP1 character store's address / 8.
 */
uint16_t sor2_render_build_sprites(const rnd_sprite_words_t *w, bool h40, uint16_t srca_base,
                                   rnd_word_t (*cmds)[8], uint16_t first, uint16_t limit);

/*
 * NBG0/NBG1 line scroll from the snapshot: 224 fix16 values a plane (the
 * integer in the high half), ((0 - (word & 0x3FF)) & mask_x) << 16, for
 * horizontal scroll mode 1, 2 or 3 (register 11 bits 1-0).
 */
void sor2_render_line_scroll(uint8_t mode, uint16_t mask_x, volatile int32_t *ls_a,
                             volatile int32_t *ls_b);

#endif
