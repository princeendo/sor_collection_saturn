#ifndef SAT_LOADING_H
#define SAT_LOADING_H

/*
 * The loading screen (M1.3-polish). The launcher draws it (ui_shelf.c, ui_loading_show) and
 * starts the game under it; the game leaves it up while it reads its packs, moves the bar,
 * and takes it down before its renderer starts. It is VDP2 only, so the VDP1 may be reset.
 *
 * Yaul's __vdp_init clears all VDP memory at every program start (D-166). A native game is
 * linked with sat_vdp_boot.c in its place, which leaves the VDP2's memory and the display
 * alone when the note below is there.
 */
#include <stdbool.h>
#include <stdint.h>

#include <yaul.h>

#include "sat_loading_bar.h"

/* The bar: 16 cells of the text layer's map, row 26, and the nine cells (0 to 8 pixels
 * full) that it is made of. The shelf's own layout is in ui_shelf.c. */
#define SAT_LOADING_BAR_CELLS 16u
#define SAT_LOADING_BAR_COL   16u
#define SAT_LOADING_ROW       26u
#define SAT_LOADING_BAR_AT    (VDP2_VRAM_ADDR(1, 0) + 256u * SAT_LOADING_ROW + 4u * SAT_LOADING_BAR_COL)
#define SAT_LOADING_BAR_CHARS VDP2_VRAM_ADDR(3, 0x1800)
#define SAT_LOADING_BAR_PAL   8u
#define SAT_LOADING_GAME_FROM 32u /* pixels, of 128: the launcher's read of the program fills these */

/* The note in VRAM: what the game must put in Yaul's copy of the registers to keep the picture. */
#define SAT_LOADING_MAGIC 0x4C4F4144u /* "LOAD" */
#define SAT_LOADING_NOTE  VDP2_VRAM_ADDR(1, 0x1F000)
typedef struct {
    uint32_t magic;
    vdp2_registers_t regs;
} sat_loading_note_t;

/* Launcher: the picture is on the screen as Yaul's registers have it; `bytes` will be read. */
void sat_loading_begin(uint32_t bytes);
/* Game, after sat_video_init: take the picture over, if one is up. */
void sat_loading_take(uint32_t bytes);
/* A read of `bytes` starts now, and the one before it is done. */
void sat_loading_read(uint32_t bytes);
/* The picture is up. */
bool sat_loading_up(void);
/* The bar stops and the note goes: the shelf or the text console comes instead. */
void sat_loading_cancel(void);
/* Game: the display off at a VBlank, VDP2 memory cleared, Yaul's registers as after
 * sat_video_init, the display on again (black). Nothing if no picture is up. */
void sat_loading_end(void);

#endif
