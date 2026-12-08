/*
 * The story intro's last timed fade (M2.2c): its start, which the VBlank
 * work ($023564, sor2_story_vblank) then steps, as the fade in's
 * (sor2_story_fade_start.c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    FADE_MODE = 0xFFFF9151u,   /* byte: 2 fade out */
    FADE_LEVEL = 0xFFFF9158u,  /* word: the darkening level */
    FADE_PERIOD = 0xFFFF915Au, /* word: frames between steps */
    FADE_TIMER = 0xFFFF915Cu,  /* word */
    FADE_OFFSET = 0xFFFF915Eu, /* word: into the palette buffer */
    FADE_COUNT = 0xFFFF9160u,  /* word: colours - 1 */
    FADE_SRC = 0xFFFF9162u,    /* long: the colours */
    FADE_OUT = 2u,
    FADE_BRIGHTEST = 0u,
};

/*
 * @routine $023014
 *
 * Start the story's timed fade out: mode 2 at level 0, `period` (D1.W)
 * frames a step (the timer starts there too), `count` + 1 colours (D7.W)
 * from `src` (A6) at `offset` (D6.W) in the palette buffer. Its only
 * caller, the intro's step 5 ($022FB2), passes $801E, 0, $1F and $027A30
 * and reads no register or flag it leaves; it changes none.
 */
void sor2_story_fade_out_start(uint16_t period, uint16_t offset, uint16_t count, uint32_t src) {
    sor2_w8(FADE_MODE, FADE_OUT);
    sor2_w16(FADE_LEVEL, FADE_BRIGHTEST);
    sor2_w16(FADE_PERIOD, period);
    sor2_w16(FADE_TIMER, period);
    sor2_w16(FADE_OFFSET, offset);
    sor2_w16(FADE_COUNT, count);
    sor2_w32(FADE_SRC, src);
}
