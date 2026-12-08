/*
 * Stage palette fades (M2.2b): the fade to black at the end of an area
 * ($008812) and the area's palette from the stage script ($0099F0),
 * through the palette buffer writer $0018D0.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    FADING = 0xFFFFFC3Fu,       /* byte: $FF while a fade runs */
    FADE_LEVEL = 0xFFFFFC30u,   /* word: the darkening level, 0-8 */
    FADE_SAVE_D6 = 0xFFFFFC36u, /* word: the caller's D6 */
    FADE_SAVE_D7 = 0xFFFFFC38u, /* word: the caller's D7 */
    FADE_SAVE_A6 = 0xFFFFFC32u, /* long: the caller's A6 */
    FADE_WAIT = 0xFFFFFC3Au,    /* word: frames to the next level */
    GAME_MODE = 0xFFFFFC18u,    /* word: 2, the duel */
    STAGE = 0xFFFFFC42u,        /* word */
    AREA = 0xFFFFFC44u,         /* word */
    PLAYER2_KIND = 0xFFFFF00Cu, /* word: player 2's character */
    PALETTE_RAM = 0xFFFFFC68u,  /* the first colour, from work RAM */
    PALETTE_HUD = 0x00A5E2u,    /* fifteen HUD colours */
    PALETTE_DUEL = 0x01090Au,   /* longs by character: the duel's second palette */
    AREA_PALETTES = 0x00983Cu,  /* by stage, then by area: word offsets to the palettes */
    SCRIPT_TIMER = 0xFFFFFA40u, /* word */
};

/* The area's palette: the table at AREA_PALETTES + stage + (the signed
 * word there), then + area + (the signed word there). */
static uint32_t area_palette(void) {
    uint32_t p = (uint32_t)(AREA_PALETTES + (int32_t)(int16_t)sor2_r16(STAGE));
    p = (uint32_t)(p + (int32_t)(int16_t)sor2_be16(sor2_data(p, 2u)));
    p = (uint32_t)(p + (int32_t)(int16_t)sor2_r16(AREA));
    return (uint32_t)(p + (int32_t)(int16_t)sor2_be16(sor2_data(p, 2u)));
}

/*
 * @routine $008812
 *
 * Fade the screen to black: $FFFC3F set, level $FFFC30 from 0 up to 8;
 * the caller's D6, D7 and A6 (`d6`, `d7`, `a6`, which the dispatcher
 * $0081FA and $00897E pass on) kept at $FFFC36, $FFFC38 and $FFFC32. At
 * each level, five frames ($001A18 with 0, $FFFC3A from 4 down past 0),
 * then the palette buffer ($0018D0) darkened by the level: the colour at
 * $FFFC68 at offset 0, the fifteen HUD colours at $00A5E2 at offset 2,
 * in the duel ($FFFC18 = 2) player 2's character palette (the long at
 * $01090A + 2 * $FFF00C) at offset $20 (16 colours), and the area's
 * palette at offset $40 (32 colours). It returns the D2 it leaves
 * (`d2` is its caller's): only its frame waits' linked placement
 * ($01101A, sor2_wait_frames_left) changes D2's upper word, which the
 * area set-ups read (sor2_area_setup). Its callers ($008512, $008A3A,
 * $0105AA) read no other register it leaves.
 */
uint32_t sor2_screen_fade_out(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    sor2_w8(FADING, 0xFFu);
    sor2_w16(FADE_LEVEL, 0u);
    sor2_w16(FADE_SAVE_D6, d6);
    sor2_w16(FADE_SAVE_D7, d7);
    sor2_w32(FADE_SAVE_A6, a6);
    do {
        sor2_w16(FADE_WAIT, 4u);
        do {
            d2 = sor2_wait_frames_left(0u, (sor2_left_t){0u, 0u, 0u, 0u, d2, 0u}).d2;
            sor2_w16(FADE_WAIT, (uint16_t)(sor2_r16(FADE_WAIT) - 1u));
        } while ((sor2_r16(FADE_WAIT) & 0x8000u) == 0u);
        sor2_fade_palette(PALETTE_RAM, 0u, sor2_r16(FADE_LEVEL), 0u);
        sor2_fade_palette(PALETTE_HUD, 2u, sor2_r16(FADE_LEVEL), 0x0Eu);
        if (sor2_r16(GAME_MODE) == 2u) {
            const uint16_t k = (uint16_t)(sor2_r16(PLAYER2_KIND) * 2u);
            const uint32_t pal = sor2_be32(sor2_data((uint32_t)(PALETTE_DUEL + (int32_t)(int16_t)k), 4u));
            sor2_fade_palette(pal, 0x20u, sor2_r16(FADE_LEVEL), 0x0Fu);
        }
        sor2_fade_palette(area_palette(), 0x40u, sor2_r16(FADE_LEVEL), 0x1Fu);
        sor2_w16(FADE_LEVEL, (uint16_t)(sor2_r16(FADE_LEVEL) + 1u));
    } while (sor2_r16(FADE_LEVEL) != 8u);
    return d2;
}

/*
 * @routine $0099F0
 *
 * A stage script command (from the jump table at $009382): the script
 * timer $FFFA40 = $E0, then the palette buffer ($0018D0, which the
 * original jumps to) from the area's palette `src` with the dispatcher's
 * registers: `src` (A6), `offset` (D6, $40), `level` (D5, 0) and `count`
 * (D7, $1F). The callers of $00910C read no register it leaves.
 */
void sor2_script_area_palette(uint32_t src, uint16_t offset, uint16_t level, uint16_t count) {
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
    sor2_fade_palette(src, offset, level, count);
}
