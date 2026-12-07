/*
 * The display switched on through the VDP's mode register 1 (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    VDP_REG1 = 0xFFFFFDF6u, /* word: the register write $81xx kept for mode register 1 */
};

/*
 * @routine $00A268
 *
 * Switch the display on: bit 6 of the kept register write's low byte
 * ($FFFDF7) set, and the word $FFFDF6 written to the VDP control port.
 * It changes no register; its callers ($00A292, $00A2B6 and the other
 * screen set-ups) read none it leaves.
 */
void sor2_vdp_display_on(void) {
    sor2_w8(VDP_REG1 + 1u, (uint8_t)(sor2_r8(VDP_REG1 + 1u) | 0x40u));
    sor2_vdp_ctrl(sor2_r16(VDP_REG1));
}
