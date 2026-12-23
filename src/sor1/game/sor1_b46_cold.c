/* Batch 46, cold: the game mode that opens the best scores. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_CTRL = 0xC00004 };

/* @routine $009128
 * A game mode ($FFFF00): the screen of the best scores, with the display off while it is made, and on
 * to the next mode, whose routine $009152 the original runs into. */
void sor1_scores_open(void) {
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
    sor1_vdp_clear();
    sor1_scores_screen();
    sor1_pads_ignore();
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
    sor1_w16(0xFFFF00u, (uint16_t)(sor1_r16(0xFFFF00u) + 2u));
    sor1_restart_check();
}
