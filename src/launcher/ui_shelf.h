#ifndef UI_SHELF_H
#define UI_SHELF_H

/*
 * The shelf's pictures (M1.2, master plan §7): the boxes as VDP1 distorted
 * sprites, the city, the floor and the text on VDP2. What the menus do is in
 * shelf_model.c.
 *
 * COVERS.PAK stays whole in Low WRAM from 0x00200000, so an edition's cover
 * needs no CD read. Its end lies in the staging area: a launch overwrites it,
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

#endif
