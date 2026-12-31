#ifndef UI_SHELF_H
#define UI_SHELF_H

/*
 * The shelf's pictures (M1.2, master plan §7): the boxes as VDP1 distorted
 * sprites, the city, the floor and the text on VDP2. What the menus do is in
 * shelf_model.c.
 *
 * COVERS.PAK stays whole in Low WRAM from 0x00200000, so an edition's cover
 * needs no CD read. It lies in the staging area (SoR3's: all of it, the others': its end): a launch overwrites it,
 * and ui_shelf_reload reads it again when the launch fails.
 */

#include <stdbool.h>

#include "shelf_model.h"

/* After sat_video_init and sat_pak_init. NULL, or what is wrong. */
const char *ui_shelf_init(const shelf_t *s);
/* One frame: draw, commit, wait for the VBlank. `note` is a line for the
 * bottom of the screen when the model has no message (NULL: none), `warning`
 * one for the top. */
void ui_shelf_frame(const shelf_t *s, const sat_save_t *save, const char *note, const char *warning);
const char *ui_shelf_reload(void);
/* `also` runs once while the drive reads COVERS.PAK at the start (NULL: nothing). */
void ui_shelf_during_load(void (*also)(void));
/* The loading screen (sat_loading.h) with this edition's cover, for a launch that
 * will read `bytes` first; and the shelf again after a launch that failed. */
void ui_loading_show(uint8_t edition, uint32_t bytes);
void ui_loading_hide(void);
/* Another screen had the text layer: write all of the shelf's again. */
void ui_shelf_redraw(void);

/* --- What the other screens draw with (ui_jukebox.c), after ui_shelf_init --- */

/* Text: 28 rows of 40 columns, printable ASCII; sent to VDP2 by ui_text_show,
 * only the rows that changed. */
enum { PAL_WHITE = 4, PAL_GREY, PAL_YELLOW, PAL_RED, PAL_BAR };
void ui_text_clear(void);
void ui_put(unsigned row, unsigned col, unsigned pal, bool panel, const char *str);
void ui_centre(unsigned row, unsigned pal, const char *str);
/* `width` columns of panel with a text from its second column. */
void ui_bar(unsigned row, unsigned col, unsigned width, unsigned pal, const char *str);
void ui_text_show(void);

/* VDP1: a list per frame, one-colour rectangles (RGB1555, bit 15 set). */
void ui_list_begin(void);
void ui_rect(int16_t x, int16_t y, int16_t width, int16_t height, uint16_t colour);

/* The frame's end: the list drawn, the VBlank waited for, the frame counted.
 * Six fields of sat_diag_t in this order. ui_frame_start after a load leaves
 * the load out of the count. */
typedef struct {
    uint32_t frames, ticks_max, ticks_tick, late, v1_dropped, v1_line_max;
} ui_counts_t;
void ui_commit(ui_counts_t *n);
void ui_frame_start(void);

#endif
