/*
 * Palette fades over several frames (M2.2b): the palette buffer darkened a
 * step a frame group, with the frame waits between. The fade's state is
 * kept in work RAM at $FFFC2E-$FFFC3B as the original keeps it, since the
 * frame waits run the object pass between the steps.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    FADE_DELAY = 0xFFFFFC2Eu,  /* word: frame waits a step (a DBF-style count) */
    FADE_LEVEL = 0xFFFFFC30u,  /* word: the darkening level, 7 (dark) to 0 */
    FADE_SRC = 0xFFFFFC32u,    /* long: the colours */
    FADE_OFFSET = 0xFFFFFC36u, /* word: the palette buffer offset */
    FADE_COUNT = 0xFFFFFC38u,  /* word: colours - 1 */
    FADE_WAIT = 0xFFFFFC3Au,   /* word: frame waits left in this step */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: the mode register 2 write ($81xx) */
    MODE2_DISPLAY = 0x40u,     /* its low byte's display enable bit */
};

/* Keep the fade's inputs, as both fades do first. */
static void fade_begin(uint16_t level, uint32_t src, uint16_t offset, uint16_t count, uint16_t delay) {
    sor2_w16(FADE_LEVEL, level);
    sor2_w16(FADE_DELAY, delay);
    sor2_w16(FADE_OFFSET, offset);
    sor2_w16(FADE_COUNT, count);
    sor2_w32(FADE_SRC, src);
}

/* Wait $FFFC2E + 1 frame groups (each one $001A18 call with no extra
 * frames), counting down in $FFFC3A to -1, then darken the colours to the
 * level $FFFC30. */
static void fade_step(void) {
    sor2_w16(FADE_WAIT, sor2_r16(FADE_DELAY));
    do {
        sor2_wait_frames(0u);
        sor2_w16(FADE_WAIT, (uint16_t)(sor2_r16(FADE_WAIT) - 1u));
    } while ((sor2_r16(FADE_WAIT) & 0x8000u) == 0u);
    sor2_fade_palette(sor2_r32(FADE_SRC), sor2_r16(FADE_OFFSET), sor2_r16(FADE_LEVEL), sor2_r16(FADE_COUNT));
}

/*
 * @routine $001824
 *
 * Fade in: `count` + 1 colours (D7.W) from `src` (A6) to the palette
 * buffer at `offset` (D6.W), from level 7 to 0, each step after `delay` + 1
 * frame waits (D1.W); after each step one more frame and the display
 * turned on (bit 6 of $FFFDF7 set, $FFFDF6 written to the VDP). Its
 * callers ($0057F4, $005CD4, $008260 and others) read no register it
 * leaves.
 */
void sor2_fade_in(uint32_t src, uint16_t offset, uint16_t count, uint16_t delay) {
    fade_begin(7u, src, offset, count, delay);
    do {
        fade_step();
        sor2_wait_frames(0u);
        sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) | MODE2_DISPLAY));
        sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
        sor2_w16(FADE_LEVEL, (uint16_t)(sor2_r16(FADE_LEVEL) - 1u));
    } while ((sor2_r16(FADE_LEVEL) & 0x8000u) == 0u);
}

/*
 * @routine $001884
 *
 * Fade out: as $001824 from level 0 to 7, with no extra frame or display
 * write after a step. Its callers ($008D1A, $00F86C, $023150) read no
 * register it leaves.
 */
void sor2_fade_out(uint32_t src, uint16_t offset, uint16_t count, uint16_t delay) {
    fade_begin(0u, src, offset, count, delay);
    do {
        fade_step();
        sor2_w16(FADE_LEVEL, (uint16_t)(sor2_r16(FADE_LEVEL) + 1u));
    } while (sor2_r16(FADE_LEVEL) != 8u);
}
