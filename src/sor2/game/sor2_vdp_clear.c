/*
 * Clearing VDP tables at a screen change (M2.2b): parts of $00164C's
 * reset, called from it alone. Port writes go out in the original's order
 * and sizes (sor2_dev_write).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    SPRITE_BUFFER = 0xFFFFEC80u,      /* the sprite list built each frame */
    VRAM_SPRITES = 0x54000003u,       /* VRAM write at $D400: the sprite table */
    VRAM_HSCROLL = 0x58000003u,       /* VRAM write at $D800: the horizontal scroll table */
    VSRAM_START = 0x40000010u,        /* VSRAM write at 0 */
    VSRAM_WORDS = 40u,
};

static void vdp_data32(uint32_t v) { sor2_dev_write(0xC00000u, v, 4u); }

/*
 * @routine $001688
 *
 * Clear the first sprite entry: the long at $FFEC80 and the first long of
 * the VRAM sprite table ($D400). Its caller ($001674) reads no register.
 */
void sor2_clear_sprites(void) {
    sor2_w32(SPRITE_BUFFER, 0u);
    sor2_vdp_ctrl32(VRAM_SPRITES);
    vdp_data32(0u);
}

/*
 * @routine $0016A2
 *
 * Clear the first long of the VRAM horizontal scroll table ($D800). Its
 * caller ($00165E) reads no register.
 */
void sor2_clear_hscroll(void) {
    sor2_vdp_ctrl32(VRAM_HSCROLL);
    vdp_data32(0u);
}

/*
 * @routine $0016B8
 *
 * Clear the 40 words of VSRAM (the vertical scroll). Its caller
 * ($001662) reads none of the registers it leaves (D5, D6, D7).
 */
void sor2_clear_vscroll(void) {
    sor2_vdp_ctrl32(VSRAM_START);
    for (unsigned i = 0; i < VSRAM_WORDS; i++) sor2_vdp_data(0u);
}
