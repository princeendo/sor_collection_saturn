/*
 * The area set-up handlers of stages 2 to 8 and the duel (M2.2c): the
 * targets of $00910C's jump at $009382 (table $0098DC) that
 * sor2_area_setup (sor2_flow_area.c) calls. Each gets the caller's D3.B
 * (`d3`) and the area's palette (`palette`, $00910C's A6) where it goes
 * on to the shared tail at $00A482 (sor2_area_start_tail), which reads
 * them; $00910C also sets D5.W = 0, D6.W = $40 and D7.W = $1F, which the
 * handlers save and restore (MOVEM) around their own work. The callers
 * of $00910C read no register a handler leaves.
 *
 * Bytes they set: $FFFC40 and $FFFC41 (the area's scroll locks),
 * $FFFC68 (the first colour), $FFFC72/$FFFC74 (the scroll limits) and
 * $FFFA40 (the stage script's timer).
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    SCRIPT_TIMER = 0xFFFFFA40u, /* word: the stage script's timer */
    LOCK_X = 0xFFFFFC40u,       /* byte */
    LOCK_Y = 0xFFFFFC41u,       /* byte */
    FIRST_COLOUR = 0xFFFFFC68u, /* word: the colour at palette offset 0 */
    LIMIT = 0xFFFFFC72u,        /* word */
    LIMIT_NEXT = 0xFFFFFC74u,   /* word (long at $00A0CA) */
    SCROLL_X = 0xFFFFFC1Au,     /* long */
    SCROLL_Y = 0xFFFFFC1Eu,     /* long */
    SCROLL_X2 = 0xFFFFFC22u,    /* long */
    SCROLL_Y2 = 0xFFFFFC26u,    /* long */
    TILE_CMD = 0x77E00002u,     /* the handlers' tiles: VRAM $37E0 */
    TILE_REGS = 0x94049310u,
};

static void locks(uint8_t x, uint8_t y) {
    sor2_w8(LOCK_X, x);
    sor2_w8(LOCK_Y, y);
}

/*
 * @routine $009B6E
 *
 * The stage script's timer $FFFA40 = $E0 (as $009A0E).
 */
void sor2_area_setup_009b6e(void) {
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
}

/*
 * @routine $009C9C
 *
 * $FFFC72 cleared, the sound $0117, the scroll locks cleared, the tail.
 */
void sor2_area_setup_009c9c(uint8_t d3, uint32_t palette) {
    sor2_w16(LIMIT, 0u);
    sor2_sound_request(0x0117u);
    locks(0u, 0u);
    sor2_area_start_tail(d3, palette);
}
