/*
 * The VBlank work of the story screens (M2.2b): the attract intro (game
 * mode $24, main loop $022F34) and the ending (mode $1C, $021FD4) share
 * the handler $023564, which the VBlank handler $00049A calls through its
 * mode table at $0011B8. Each frame it reads the pads, animates one tile,
 * steps the palette fades, sends the scroll values (by DMA or by hand),
 * moves to the next scene and cycles four colours.
 *
 * The scroll DMAs take the Z80 bus ($A11100) around their port writes, as
 * the original does; device writes and reads go through sor2_dev_write and
 * sor2_dev_read in its order and sizes. Its interrupt masking (ORI
 * #$0700,SR) is left out.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    Z80_BUS = 0xA11100u,          /* word $0100: request the bus; byte bit 0 set: not granted yet */
    MODE2_COPY = 0xFFFFFDF6u,     /* word: VDP mode register 2 command ($81xx) */
    DMA_ENABLE = 0x0010u,         /* mode register 2 bit 4 */
    PALETTE_DIRTY = 0xFFFFFC4Bu,  /* byte: $FF, send the palette buffer */

    /* the animated tile */
    TILE_ON = 0xFFFF9150u,        /* byte: nonzero, the animation runs */
    TILE_LEFT = 0xFFFF9152u,      /* word: tiles left to send */
    TILE_LIST = 0xFFFF9154u,      /* long: the next word of the list of offsets to tiles */
    TILE_VRAM = 0x75000000u,      /* VRAM write at $3500 (tile $1A8) */
    TILE_WORDS = 16u,
    TILE_PERIOD = 0xFFFF913Eu,    /* byte: frames between tiles (0: none) */
    TILE_TIMER = 0xFFFF913Fu,     /* byte */

    /* the timed palette fade */
    FADE_MODE = 0xFFFF9151u,      /* byte: 1 fade in (the level down to 0), other nonzero fade out (up to 8), 0 none */
    FADE_LEVEL = 0xFFFF9158u,     /* word */
    FADE_PERIOD = 0xFFFF915Au,    /* word: frames between steps */
    FADE_TIMER = 0xFFFF915Cu,     /* word */
    FADE_OFFSET = 0xFFFF915Eu,    /* word: into the palette buffer */
    FADE_COUNT = 0xFFFF9160u,     /* word: colours - 1 */
    FADE_SRC = 0xFFFF9162u,       /* long: the colours */

    SCENE_TIMER = 0xFFFF910Eu,    /* word: counts down to 0 */

    /* the scroll values */
    VSCROLL_DMA = 0xFFFFFC40u,    /* byte: nonzero, VSRAM by DMA from $FFEBB0 */
    HSCROLL_DMA = 0xFFFFFC41u,    /* byte: nonzero, H scroll by DMA from $FFE7B0 */
    PLANES_SWAPPED = 0xFFFFFC55u, /* byte: nonzero, the planes' values in the other order */
    VSCROLL_A = 0xFFFFFC1Eu,      /* words */
    VSCROLL_B = 0xFFFFFC26u,
    VSCROLL_B_ADD = 0xFFFFFC4Eu,
    HSCROLL_A = 0xFFFFFC1Au,
    HSCROLL_B = 0xFFFFFC22u,
    VSCROLL_TABLE = 0xFFFFEBB0u,
    HSCROLL_TABLE = 0xFFFFE7B0u,
    SCROLL_MODE = 0x8B00u,        /* VDP register 11: full-screen scroll */
    SCROLL_MODE_LINES = 3u,       /* + line H scroll when H scroll goes by DMA */

    /* the next scene */
    SCENE_WAIT = 0xFFFF910Du,     /* byte: nonzero, wait for the object below to pass X $40 */
    SCENE = 0xFFFF9102u,          /* word */
    SCENE_NEW = 0xFFFF9112u,      /* byte: $FF on a new scene */
    SCENE_OBJ = 0xFFFFF300u,      /* the object watched; +$20 word: X */
    SCENE_OBJ2 = 0xFFFFF400u,
    SCENE_X_LIMIT = 0x40u,
    SCENE_SPEED = 0x5555u,        /* long at +$40 of both objects */
    SCENE_FRAMES = 0xB4u,
    SCENE_BLACK = 0xFFFFEC40u,    /* palette line 2, colours 0-7, cleared */

    /* the fade in and fade out over a number of frames */
    FADE_IN_FRAMES = 0xFFFF9104u, /* word */
    FADE_OUT_FRAMES = 0xFFFF9106u,
    FADE_OUT_LEVEL = 0xFFFF9108u, /* word: from 7 down */
    FADE_IN_LEVEL = 0xFFFF910Au,  /* word: from 0 up */
    FADE_OUT_STEP = 0xFFFF9120u,  /* long, 16.16: frames a level */
    FADE_OUT_LEFT = 0xFFFF9124u,  /* long, 16.16 */
    FADE_IN_STEP = 0xFFFF9128u,
    FADE_IN_LEFT = 0xFFFF912Cu,
    FADE_LEVELS = 8u,
    FADE_TOP = 7u,
    FADE_PALETTE = 0xFFFFEC42u,   /* the offset's low byte is used: $42 */
    STORY_SRC = 0xFFFF911Au,      /* long: the colours */
    STORY_COUNT = 0xFFFF911Eu,    /* word: colours - 1 */

    /* the colour cycle */
    CYCLE_HOLD = 0xFFFF910Cu,     /* byte: nonzero, no cycle */
    CYCLE_TIMER = 0xFFFFFC16u,    /* byte: frames between steps */
    CYCLE_FRAMES = 8u,
    CYCLE_INDEX = 0xFFFF9100u,    /* word: 15 down to 0 */
    CYCLE_LAST = 0x0Fu,
    CYCLE_TABLE = 0x0237A8u,      /* 16 entries of four colour words */
    CYCLE_COLOURS = 0xFFFFEC20u,  /* palette line 1: +$14, then +$0E, +$10, +$12 */
};

/*
 * @routine $02383A
 *
 * `num` / `den` (D4.W, D5.W) as a 16.16 fixed-point long (two DIVUs),
 * returned in D4; `num` itself when `den` is 0. Its callers ($023878,
 * $0238C8) read D4 alone.
 */
uint32_t sor2_div_fixed(uint16_t num, uint16_t den) {
    if (den == 0u) return num;
    const uint32_t q = (uint32_t)num / den;
    const uint32_t r = (uint32_t)num % den;
    if (r == 0u) return q << 16;
    return q << 16 | (r << 16) / den;
}

/*
 * @routine $023902
 *
 * Fade the story's colours (the long at $FF911A, $FF911E + 1 of them)
 * into the palette buffer at the low byte of `pal` (A0) at level 7 -
 * `level` (D3.W), through $0018D0 (a JMP there). Its callers ($0238AA,
 * $0238FC) return at once.
 */
void sor2_story_fade(uint32_t pal, uint16_t level) {
    sor2_fade_palette(sor2_r32(STORY_SRC), (uint16_t)(pal & 0xFFu), (uint16_t)(FADE_TOP - level),
                      sor2_r16(STORY_COUNT));
}

/*
 * @routine $023864
 *
 * One frame of a fade in over $FF9104 frames: on its first frame (level
 * $FF910A 0) the frames a level, $FF9104 / 8 as 16.16, go to $FF9128 and
 * $FF912C. Each frame counts $FF9104 and $FF912C's whole part down; when
 * the whole part is not above 0 the level goes up, $FF9128 is added to
 * $FF912C and the colours are faded at 7 - the old level. Its caller
 * ($023564) reads no register.
 */
void sor2_story_fade_in_step(void) {
    const uint16_t frames = sor2_r16(FADE_IN_FRAMES);
    if (frames == 0u) return;
    const uint16_t level = sor2_r16(FADE_IN_LEVEL);
    if (level == 0u) {
        const uint32_t step = sor2_div_fixed(frames, FADE_LEVELS);
        sor2_w32(FADE_IN_STEP, step);
        sor2_w32(FADE_IN_LEFT, step);
    }
    sor2_w16(FADE_IN_FRAMES, (uint16_t)(frames - 1u));
    const uint16_t left = (uint16_t)(sor2_r16(FADE_IN_LEFT) - 1u);
    sor2_w16(FADE_IN_LEFT, left);
    if ((int16_t)left > 0) return;
    sor2_w16(FADE_IN_LEVEL, (uint16_t)(level + 1u));
    sor2_w32(FADE_IN_LEFT, sor2_r32(FADE_IN_LEFT) + sor2_r32(FADE_IN_STEP));
    sor2_story_fade(FADE_PALETTE, level);
}

/*
 * @routine $0238B0
 *
 * One frame of a fade out over $FF9106 frames, as $023864 with the level
 * $FF9108 going down from 7 and the 16.16 values at $FF9120 and $FF9124.
 * Its caller ($023564) reads no register.
 */
void sor2_story_fade_out_step(void) {
    const uint16_t frames = sor2_r16(FADE_OUT_FRAMES);
    if (frames == 0u) return;
    const uint16_t level = sor2_r16(FADE_OUT_LEVEL);
    if (level == FADE_TOP) {
        const uint32_t step = sor2_div_fixed(frames, FADE_LEVELS);
        sor2_w32(FADE_OUT_STEP, step);
        sor2_w32(FADE_OUT_LEFT, step);
    }
    sor2_w16(FADE_OUT_FRAMES, (uint16_t)(frames - 1u));
    const uint16_t left = (uint16_t)(sor2_r16(FADE_OUT_LEFT) - 1u);
    sor2_w16(FADE_OUT_LEFT, left);
    if ((int16_t)left > 0) return;
    sor2_w16(FADE_OUT_LEVEL, (uint16_t)(level - 1u));
    sor2_w32(FADE_OUT_LEFT, sor2_r32(FADE_OUT_LEFT) + sor2_r32(FADE_OUT_STEP));
    sor2_story_fade(FADE_PALETTE, level);
}

/*
 * @routine $023504
 *
 * While $FF910D is set, wait for the object at $FFF300 to reach X
 * (+$20, signed) $40: below it, it and $FFF400 get the long $5555 at +$40
 * and the wait goes on; there, the wait ends ($FF910D cleared), the scene
 * $FF9102 goes up, $FF9112 is set, $FF910E is 180 frames, palette line
 * 2's first eight colours are cleared and $FFFC4B set. Its caller
 * ($023564) reads no register.
 */
void sor2_story_next_scene(void) {
    if (sor2_r8(SCENE_WAIT) == 0u) return;
    sor2_w8(SCENE_WAIT, 0u);
    if ((int16_t)sor2_r16(SCENE_OBJ + 0x20u) < (int16_t)SCENE_X_LIMIT) {
        sor2_w32(SCENE_OBJ + 0x40u, SCENE_SPEED);
        sor2_w32(SCENE_OBJ2 + 0x40u, SCENE_SPEED);
        sor2_w8(SCENE_WAIT, 0xFFu);
    }
    if (sor2_r8(SCENE_WAIT) != 0u) return;
    sor2_w16(SCENE, (uint16_t)(sor2_r16(SCENE) + 1u));
    sor2_w8(SCENE_NEW, 0xFFu);
    sor2_w16(SCENE_TIMER, SCENE_FRAMES);
    for (uint32_t i = 0; i < 4u; i++) sor2_w32(SCENE_BLACK + 4u * i, 0u);
    sor2_w8(PALETTE_DIRTY, 0xFFu);
}

/*
 * @routine $023776
 *
 * One step of the colour cycle: $FFFC16 = 8 frames to the next; the
 * index $FF9100 counts down from 15 (back to 15 below 0), and its entry
 * (before the count) in the table at $0237A8 gives the colour at $FFEC34.
 * Returns the entry's next word (A0), which $023828 reads with A1, always
 * $FFEC20; the dispatcher at $02376E that jumps here reads nothing.
 */
uint32_t sor2_story_cycle_colour(void) {
    sor2_w8(CYCLE_TIMER, CYCLE_FRAMES);
    const uint16_t index = sor2_r16(CYCLE_INDEX);
    const uint16_t next = (uint16_t)(index - 1u);
    sor2_w16(CYCLE_INDEX, next);
    if ((int16_t)next < 0) sor2_w16(CYCLE_INDEX, CYCLE_LAST);
    const uint32_t entry = CYCLE_TABLE + (uint32_t)(int32_t)(int16_t)(uint16_t)(index * 8u);
    sor2_w16(CYCLE_COLOURS + 0x14u, sor2_be16(sor2_data(entry, 2u)));
    return entry + 2u;
}

/*
 * @routine $022AFE
 *
 * When $FF9150 is set, send the next tile of the animation: the word at
 * $FF9154 (a pointer) is an offset from itself to 16 words, written to
 * VRAM $3500; the pointer moves to the next word and the count $FF9152
 * goes down, ending the animation when it is not above 0. Its caller
 * ($023584) reads no register.
 */
void sor2_story_animate_tile(void) {
    if (sor2_r8(TILE_ON) == 0u) return;
    const uint32_t list = sor2_r32(TILE_LIST);
    const uint32_t tile = list + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(list, 2u));
    sor2_vdp_ctrl32(TILE_VRAM);
    for (uint32_t i = 0; i < TILE_WORDS; i++) sor2_vdp_data(sor2_be16(sor2_data(tile + 2u * i, 2u)));
    sor2_w32(TILE_LIST, list + 2u);
    const uint16_t left = (uint16_t)(sor2_r16(TILE_LEFT) - 1u);
    sor2_w16(TILE_LEFT, left);
    if ((int16_t)left <= 0) sor2_w8(TILE_ON, 0u);
}

static void z80_bus_take(void) {
    sor2_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUS, 1u) & 1u) != 0u) {}
}

/* A DMA from work RAM to VSRAM or VRAM, with the Z80 bus taken: DMA on
 * in mode register 2, the length and source registers, the two command
 * words, mode register 2 back, the command again without DMA and the
 * first word by hand. */
static void scroll_dma(uint32_t lengths, uint32_t source, uint16_t cmd_hi, uint16_t cmd_lo,
                       uint32_t cmd, uint32_t first) {
    z80_bus_take();
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | DMA_ENABLE));
    sor2_vdp_ctrl32(lengths);
    sor2_vdp_ctrl32(source);
    sor2_vdp_ctrl(0x977Fu);
    sor2_vdp_ctrl(cmd_hi);
    sor2_vdp_ctrl(cmd_lo);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(cmd);
    sor2_vdp_data(sor2_r16(first));
    sor2_dev_write(Z80_BUS, 0u, 2u);
}

/*
 * @routine $023564
 *
 * The story screens' VBlank work (intro and ending; mode table $0011B8):
 * the pads ($0007C8); every $FF913E + 1 frames a tile ($022AFE); every
 * $FF915A + 1 frames a step of the fade at $FF9151 (1: in, the
 * darkening level $FF9158 down past 0; else out, up to 8); $FF910E counted down;
 * the planes' V scroll (VSRAM) and H scroll sent, by DMA from $FFEBB0 and
 * $FFE7B0 when $FFFC40, $FFFC41 are set, else the words at $FFFC1E,
 * $FFFC26 + $FFFC4E and $FFFC1A, $FFFC22 (the other order when $FFFC55 is
 * set), and the scroll mode ($8B00, + 3 with the H scroll DMA); the next
 * scene ($023504) and the fades ($023864, $0238B0); and, unless $FF910C
 * is set, every eight frames ($FFFC16) the colour cycle of scene
 * $FF9102: scene 0 one colour ($023776), scene 1 four ($023828). The
 * table at $023772 has entries for scenes 0 and 1 only (a later scene
 * would jump through the code after it); the route reaches the cycle
 * with no other scene ($FF9102 is $4000 in the ending, with $FF910C
 * set), and later scenes do nothing here. Its caller (the VBlank
 * handler, JSR (A1) at $00054A) reads no register.
 */
void sor2_story_vblank(void) {
    sor2_pad_frame();
    if (sor2_r8(TILE_PERIOD) != 0u) {
        const uint8_t t = (uint8_t)(sor2_r8(TILE_TIMER) - 1u);
        sor2_w8(TILE_TIMER, t);
        if ((t & 0x80u) != 0u) {
            sor2_w8(TILE_TIMER, sor2_r8(TILE_PERIOD));
            sor2_story_animate_tile();
        }
    }
    if (sor2_r8(FADE_MODE) != 0u) {
        const uint16_t t = (uint16_t)(sor2_r16(FADE_TIMER) - 1u);
        sor2_w16(FADE_TIMER, t);
        if ((t & 0x8000u) == 0u) {
            sor2_w16(FADE_TIMER, sor2_r16(FADE_PERIOD));
            sor2_fade_palette(sor2_r32(FADE_SRC), sor2_r16(FADE_OFFSET), sor2_r16(FADE_LEVEL),
                              sor2_r16(FADE_COUNT));
            if (sor2_r8(FADE_MODE) == 1u) {
                const uint16_t level = (uint16_t)(sor2_r16(FADE_LEVEL) - 1u);
                sor2_w16(FADE_LEVEL, level);
                if ((level & 0x8000u) != 0u) sor2_w8(FADE_MODE, 0u);
            } else {
                const uint16_t level = (uint16_t)(sor2_r16(FADE_LEVEL) + 1u);
                sor2_w16(FADE_LEVEL, level);
                if (level >= FADE_LEVELS) sor2_w8(FADE_MODE, 0u);
            }
        }
    }
    if (sor2_r16(SCENE_TIMER) != 0u) sor2_w16(SCENE_TIMER, (uint16_t)(sor2_r16(SCENE_TIMER) - 1u));

    uint16_t mode = SCROLL_MODE;
    if (sor2_r8(VSCROLL_DMA) != 0u) {
        scroll_dma(0x94009302u, 0x96F595D8u, 0x4000u, 0x0090u, 0x40000010u, VSCROLL_TABLE);
    } else {
        sor2_vdp_ctrl32(0x40000010u);
        const uint16_t b = (uint16_t)(sor2_r16(VSCROLL_B) + sor2_r16(VSCROLL_B_ADD));
        if (sor2_r8(PLANES_SWAPPED) != 0u) {
            sor2_vdp_data(b);
            sor2_vdp_data(sor2_r16(VSCROLL_A));
        } else {
            sor2_vdp_data(sor2_r16(VSCROLL_A));
            sor2_vdp_data(b);
        }
    }
    if (sor2_r8(HSCROLL_DMA) != 0u) {
        mode = (uint16_t)(mode + SCROLL_MODE_LINES);
        scroll_dma(0x94029300u, 0x96F395D8u, 0x5800u, 0x0083u, 0x58000003u, HSCROLL_TABLE);
    } else {
        sor2_vdp_ctrl32(0x58000003u);
        if (sor2_r8(PLANES_SWAPPED) != 0u) {
            sor2_vdp_data(sor2_r16(HSCROLL_B));
            sor2_vdp_data(sor2_r16(HSCROLL_A));
        } else {
            sor2_vdp_data(sor2_r16(HSCROLL_A));
            sor2_vdp_data(sor2_r16(HSCROLL_B));
        }
    }
    sor2_vdp_ctrl(mode);

    sor2_story_next_scene();
    sor2_story_fade_in_step();
    sor2_story_fade_out_step();
    if (sor2_r8(CYCLE_HOLD) != 0u) return;
    const uint8_t t = sor2_r8(CYCLE_TIMER);
    sor2_w8(CYCLE_TIMER, (uint8_t)(t - 1u));
    if (t >= 2u) return;
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    const uint16_t scene = sor2_r16(SCENE);
    if (scene == 0u) {
        (void)sor2_story_cycle_colour();
    } else if (scene == 1u) {
        uint32_t entry = sor2_story_cycle_colour();
        for (uint32_t i = 0; i < 3u; i++, entry += 2u)
            sor2_w16(CYCLE_COLOURS + 0x0Eu + 2u * i, sor2_be16(sor2_data(entry, 2u)));
    }
}
