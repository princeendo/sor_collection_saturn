/* Batch 68: the main menu's mode. */
#include "sor1_game.h"

SOR1_COLD_CODE

/* @routine $00919A
 * A jump to $00108E. */
void sor1_menu_mode(void) { sor1_menu_step(); }

/* @routine $009170
 * Build the main menu with the screen off (the VDP's register words at $FFFF48 and $FFFF46), then its
 * first frame. */
void sor1_menu_mode_start(void) {
    sor1_dev_write(0xC00004u, sor1_r16(0xFFFF48u), 2u);
    sor1_vdp_clear();
    sor1_menu_start();
    sor1_pads_ignore();
    sor1_dev_write(0xC00004u, sor1_r16(0xFFFF46u), 2u);
    sor1_w16(0xFFFF00u, (uint16_t)(sor1_r16(0xFFFF00u) + 2u));
    sor1_menu_mode();
}
