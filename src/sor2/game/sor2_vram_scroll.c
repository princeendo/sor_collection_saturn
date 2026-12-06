/*
 * A background layer's scroll offset (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    SCROLL_MODE = 0xFFFFFC11u,   /* byte: bits 2-3 pick the layer's base */
    SCROLL_BASES = 0x00326Eu,    /* four words: 0, -$80, -$100, -$180 */
    CAMERA_X = 0xFFFFFC22u,      /* word: the stage's X scroll */
    LAYER_X = 0xFFFFFC1Au,       /* word: the layer's X scroll */
};

/*
 * @routine $003252
 *
 * One of the scroll handlers $003162 jumps to (its table at $003176):
 * the layer's X scroll $FFFC1A = the base word that $FFFC11 bits 2-3 pick
 * from $00326E, plus half the stage's X scroll $FFFC22 (an arithmetic
 * shift). It returns to $003162's callers ($005E1E, $0076A4 and others),
 * which read no register it leaves.
 */
void sor2_layer_scroll_half(void) {
    const uint32_t pick = (uint32_t)(sor2_r8(SCROLL_MODE) & 0x0Cu) >> 1;
    const uint16_t base = sor2_be16(sor2_data(SCROLL_BASES + pick, 2u));
    sor2_w16(LAYER_X, (uint16_t)(base + (uint16_t)((int16_t)sor2_r16(CAMERA_X) >> 1)));
}
