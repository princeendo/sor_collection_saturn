/*
 * The story screens' timed fade (M2.2c): its start, which the VBlank work
 * ($023564, sor2_story_vblank) then steps.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    FADE_MODE = 0xFFFF9151u,   /* byte: 1 fade in */
    FADE_LEVEL = 0xFFFF9158u,  /* word: the darkening level */
    FADE_PERIOD = 0xFFFF915Au, /* word: frames between steps */
    FADE_TIMER = 0xFFFF915Cu,  /* word */
    FADE_OFFSET = 0xFFFF915Eu, /* word: into the palette buffer */
    FADE_COUNT = 0xFFFF9160u,  /* word: colours - 1 */
    FADE_SRC = 0xFFFF9162u,    /* long: the colours */
    FADE_IN = 1u,
    FADE_DARKEST = 7u,
};

/*
 * @routine $022FE4
 *
 * Start the story's timed fade in: mode 1 at level 7, `period` (D1.W)
 * frames a step (the timer starts there too), `count` + 1 colours
 * (D7.W) from `src` (A6) at `offset` (D6.W) in the palette buffer. Its
 * caller ($02345A) reads no register or flag it leaves; it changes none.
 */
void sor2_story_fade_in_start(uint16_t period, uint16_t offset, uint16_t count, uint32_t src) {
    sor2_w8(FADE_MODE, FADE_IN);
    sor2_w16(FADE_LEVEL, FADE_DARKEST);
    sor2_w16(FADE_PERIOD, period);
    sor2_w16(FADE_TIMER, period);
    sor2_w16(FADE_OFFSET, offset);
    sor2_w16(FADE_COUNT, count);
    sor2_w32(FADE_SRC, src);
}
