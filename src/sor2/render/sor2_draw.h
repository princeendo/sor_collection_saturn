#ifndef SOR2_DRAW_H
#define SOR2_DRAW_H

/*
 * SoR2's renderer subset for M2.2b: the frame's sprite and line scroll
 * tables, as the game writes them, turned into VDP1 sprite commands and
 * VDP2 line scroll. Its converters are copied from the hybrid port's seed
 * (saturn/port/sor2_render.c, EXP-0099), without its hook into the
 * emulated VDP; tests/c/test_sor2_draw.c checks that both give the same
 * output. No Yaul dependency: the host tests build it.
 */

#include <stdbool.h>
#include <stdint.h>

/* The tables as words in host order (on the SH-2 the 68000's order). */
typedef struct {
    uint16_t sat[320];     /* sprite table words (H32 uses 256) */
    uint16_t hscroll[512]; /* line scroll table words */
} sor2_tables_t;

extern sor2_tables_t sor2_tables;

/* Display: Original, the Genesis's 20-sprite and 320-dot line limits
 * (sor2_draw_sprites); false, Smooth: every sprite whole. */
extern bool sor2_draw_original;

/* A 32-bit word of a VDP1 command (may alias the command structure). */
typedef uint32_t __attribute__((__may_alias__)) sor2_cmd_word_t;

typedef struct {
    uint32_t head[32][2]; /* words 0-1 by priority << 4 | palette << 2 | vflip << 1 | hflip */
    uint32_t tail[4];     /* words 4-7, the same in every sprite command */
} sor2_sprite_words_t;

/*
 * Sprite commands from sor2_tables.sat into cmds[first..limit), the Mega
 * Drive link order back to front; returns the slot after the last command
 * written. srca_base: the VDP1 character store's address / 8.
 */
uint16_t sor2_draw_sprites(const sor2_sprite_words_t *w, bool h40, uint16_t srca_base,
                           sor2_cmd_word_t (*cmds)[8], uint16_t first, uint16_t limit);

/*
 * NBG0/NBG1 line scroll from sor2_tables.hscroll: 224 fix16 values a plane
 * (the integer in the high half), ((0 - (word & 0x3FF)) & mask_x) << 16,
 * for horizontal scroll mode 1, 2 or 3 (register 11 bits 1-0).
 */
void sor2_draw_line_scroll(uint8_t mode, uint16_t mask_x, volatile int32_t *ls_a, volatile int32_t *ls_b);

#endif
