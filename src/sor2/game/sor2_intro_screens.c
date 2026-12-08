/*
 * The attract intro's screens (game mode $24, M2.2b): its graphics,
 * pictures and objects, loaded between frames. Each load goes through
 * $00F6D0 (sor2_load_graphics), whose first act is a frame wait: a replay
 * of these routines ends there, so host parity checks that the wait comes
 * first, and the work after it through the callees' own specs. Their
 * interrupt masking (ORI #$0700,SR around the map writes) is left out.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MAP_BUFFER = 0xFFFFA900u,      /* a tile map, unpacked */
    PICTURE_VRAM = 0x5B800001u,    /* the pictures' tiles: VRAM $5B80 */
    MAP_TILE_ADD = 0x22DCu,        /* added to every map word: palette 1, tile $2DC */
    LOAD_FRAMES = 8u,              /* $001A18's count after each load */

    /* the full-screen picture */
    PICTURE_A_TILES = 0x025FE0u,
    PICTURE_A_MAP = 0x0275C0u,
    PICTURE_A_CMD = 0x60000003u,   /* plane B ($E000), row 0 */
    PICTURE_A_COLS = 0x27u,        /* 40 columns, 32 rows (less one) */
    PICTURE_A_ROWS = 0x1Fu,

    /* the small picture */
    PICTURE_B_TILES = 0x027A90u,
    PICTURE_B_MAP = 0x028CCAu,
    PICTURE_B_CMD = 0x63940003u,   /* plane B ($E394): row 7, column 10 */
    PICTURE_B_COLS = 0x13u,        /* 20 columns, 14 rows (less one) */
    PICTURE_B_ROWS = 0x0Du,

    /* the intro's first load */
    INTRO_TILES_A = 0x025722u,
    INTRO_TILES_A_CMD = 0x75000000u, /* VRAM $3500 */
    INTRO_TILES_B = 0x025000u,
    INTRO_TILES_B_CMD = 0x49A00001u, /* VRAM $49A0 */
    INTRO_COLOURS = 0x027A30u,       /* palette line 0: 16 colours */
    PALETTE_BUFFER = 0xFFFFEC00u,
    INTRO_OBJECTS = 0xFFFFF100u,     /* four objects, $100 bytes apart */
    INTRO_OBJECT_SIZE = 0x100u,
    INTRO_OBJECT_COUNT = 4u,
    INTRO_OBJECT_TABLE = 0x0233FCu,  /* 12 bytes an object */

    /* an intro object's fields */
    OBJ_X = 0x20u,                 /* word: the 16.16 X's whole part */
    OBJ_Y = 0x24u,
    OBJ_0E = 0x0Eu,
    OBJ_0A = 0x0Au,
    OBJ_ANIM = 0x12u,              /* long: the animation script */
    OBJ_ANIM_FIRST = 0x18u,        /* word: the script's first word */
    OBJ_FLAGS = 0x1Eu,             /* byte: cleared */
    OBJ_FRAME = 0x10u,             /* word: $FFFF */
    OBJ_1C = 0x1Cu,                /* word: 2 */
    OBJ_SPEED_X = 0x40u,           /* longs: cleared */
    OBJ_SPEED_Y = 0x44u,
    OBJ_5A = 0x5Au,
    OBJ_5E = 0x5Eu,
};

/* Load a picture's tiles, wait 9 frames, unpack its map and write it to
 * plane B. */
static void picture(uint32_t tiles, uint32_t map, uint32_t cmd, uint16_t cols, uint16_t rows) {
    sor2_load_graphics(tiles, PICTURE_VRAM);
    sor2_wait_frames(LOAD_FRAMES);
    (void)sor2_decompress(map, MAP_BUFFER);
    sor2_story_draw_map(MAP_BUFFER, cmd, cols, rows, MAP_TILE_ADD);
}

/*
 * @routine $0231BE
 *
 * The intro's full-screen picture: its tiles ($025FE0) to VRAM $5B80
 * ($00F6D0), 9 frames, its map ($0275C0) unpacked to $FFA900 and written
 * to plane B, 40 by 32, each word + $22DC. Its caller ($02316C) reads no
 * register.
 */
void sor2_intro_picture_full(void) {
    picture(PICTURE_A_TILES, PICTURE_A_MAP, PICTURE_A_CMD, PICTURE_A_COLS, PICTURE_A_ROWS);
}

/*
 * @routine $02320E
 *
 * The intro's small picture: as $0231BE with the tiles at $027A90, the
 * map at $028CCA, 20 by 14 at plane B's row 7, column 10. Its caller
 * ($0230EE) returns at once.
 */
void sor2_intro_picture_small(void) {
    picture(PICTURE_B_TILES, PICTURE_B_MAP, PICTURE_B_CMD, PICTURE_B_COLS, PICTURE_B_ROWS);
}

/*
 * @routine $02325E
 *
 * The intro's first load: tiles ($025722) to VRAM $3500 and ($025000) to
 * $49A0 ($00F6D0), 9 frames after each; palette line 0 from $027A30; and
 * the four objects at $FFF100 from the table at $0233FC (X, Y, +$0E and
 * +$0A words, the animation script at +$12 and its first word at +$18),
 * with +$1E cleared, +$10 $FFFF, +$1C 2 and the longs +$40, +$44, +$5A,
 * +$5E cleared. Its caller ($0230B0) reads no register.
 */
void sor2_intro_load(void) {
    sor2_load_graphics(INTRO_TILES_A, INTRO_TILES_A_CMD);
    sor2_wait_frames(LOAD_FRAMES);
    sor2_load_graphics(INTRO_TILES_B, INTRO_TILES_B_CMD);
    sor2_wait_frames(LOAD_FRAMES);
    for (uint32_t i = 0; i < 16u; i++)
        sor2_w16(PALETTE_BUFFER + 2u * i, sor2_be16(sor2_data(INTRO_COLOURS + 2u * i, 2u)));
    uint32_t obj = INTRO_OBJECTS;
    for (uint32_t i = 0; i < INTRO_OBJECT_COUNT; i++, obj += INTRO_OBJECT_SIZE) {
        const uint8_t *rec = sor2_data(INTRO_OBJECT_TABLE + 12u * i, 12u);
        sor2_w16(obj + OBJ_X, sor2_be16(rec));
        sor2_w16(obj + OBJ_Y, sor2_be16(rec + 2));
        sor2_w16(obj + OBJ_0E, sor2_be16(rec + 4));
        sor2_w16(obj + OBJ_0A, sor2_be16(rec + 6));
        const uint32_t anim = sor2_be32(rec + 8);
        sor2_w32(obj + OBJ_ANIM, anim);
        sor2_w16(obj + OBJ_ANIM_FIRST, sor2_be16(sor2_data(anim, 2u)));
        sor2_w8(obj + OBJ_FLAGS, 0u);
        sor2_w16(obj + OBJ_FRAME, 0xFFFFu);
        sor2_w16(obj + OBJ_1C, 2u);
        sor2_w32(obj + OBJ_SPEED_X, 0u);
        sor2_w32(obj + OBJ_SPEED_Y, 0u);
        sor2_w32(obj + OBJ_5A, 0u);
        sor2_w32(obj + OBJ_5E, 0u);
    }
}

enum {
    MODE_FLAGS = 0xFFFFFC02u,      /* byte: bit 7 set once the mode has started */
    MODE_STARTED = 0x80u,
    MODE2_COPY = 0xFFFFFDF6u,      /* word: VDP mode register 2 ($81xx) */
    DISPLAY_ON = 0x40u,            /* its low byte's bit 6 */
    FRAME_COUNT = 0xFFFFFC2Au,     /* word */
    PAD1_PRESSED = 0xFFFFFC09u,    /* bytes: newly pressed buttons */
    PAD2_PRESSED = 0xFFFFFC0Bu,
    ANY_BUTTON = 0xF0u,            /* start, A, C, B */
    GAME_MODE = 0xFFFFFC00u,       /* word */
    TITLE_MODE = 4u,
    INTRO_STEP = 0xFFFFFC44u,      /* word: the intro's step (0-6) */
    VSCROLL_DMA = 0xFFFFFC40u,     /* byte */
    SCENE_TIMER = 0xFFFF910Eu,     /* word: frames left, counted down in VBlank */
    TEXT_ON = 0xFFFF9110u,         /* byte: the story text runs ($02391E) */
    INTRO_MUSIC = 0x010Au,         /* the sound request */
    FADE_DELAY = 0x8008u,          /* the fades' D1 */
    FADE_OFFSET = 0x20u,           /* palette line 1 */
    FADE_COLOURS = 0x0Fu,
    FADE_OUT_COLOURS = 0x2Fu,      /* palette lines 1-3 */
    FIRST_COLOURS = 0x028EF6u,
    PICTURE_COLOURS = 0x027A70u,
    FIRST_FRAMES = 0x012Cu,
    PICTURE_FRAMES = 0x0258u,
    SCENE_WAIT = 0xFFFF9112u,      /* byte: set once the scene's text is done */
    LAST_FADE_PERIOD = 0x8004u,    /* step 3's timed fade in ($022FE4) */
    LAST_FADE_OFFSET = 0x40u,      /* palette line 2 */
    LAST_FADE_FRAMES = 0x3Cu,
    LAST_ANIM = 0x0232FAu,         /* step 4: the first two objects' script */
    LAST_ANIM_FRAMES = 0x07A0u,
    END_FRAMES = 0x021Cu,          /* step 5 */
};

/* The words, bytes and longs the intro clears when it starts. */
static const uint32_t k_start_words[] = { 0xFFFFFC1Au, 0xFFFFFC22u, 0xFFFFFC1Eu, 0xFFFFFC26u,
                                          SCENE_TIMER, 0xFFFFFC5Eu, 0xFFFFFC14u };
static const uint32_t k_start_bytes[] = { TEXT_ON, 0xFFFF9150u, 0xFFFF9151u, 0xFFFF913Eu,
                                          0xFFFF910Du, 0xFFFF9112u };
static const uint32_t k_start_longs[] = { 0xFFFF9026u, 0xFFFF901Eu, 0xFFFF902Au, 0xFFFF9022u };

/* $023042: the intro's first frame: display off, the VDP's registers
 * ($0015F4), the screen cleared ($00164C), the scroll and story state
 * cleared ($FF910C set: no colour cycle), the first load ($02325E), the
 * intro's music, step 0 and the small picture ($02320E). */
static void intro_start(void) {
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & ~DISPLAY_ON));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_init_regs();
    sor2_clear_screen();
    for (uint32_t i = 0; i < sizeof k_start_words / sizeof k_start_words[0]; i++) sor2_w16(k_start_words[i], 0u);
    for (uint32_t i = 0; i < sizeof k_start_bytes / sizeof k_start_bytes[0]; i++) sor2_w8(k_start_bytes[i], 0u);
    sor2_w8(0xFFFF910Cu, 0xFFu);
    sor2_w16(0xFFFF9104u, 0u);
    sor2_w16(0xFFFF9106u, 0u);
    sor2_intro_load();
    sor2_sound_request(INTRO_MUSIC);
    sor2_w16(INTRO_STEP, 0u);
    for (uint32_t i = 0; i < sizeof k_start_longs / sizeof k_start_longs[0]; i++) sor2_w32(k_start_longs[i], 0u);
    sor2_intro_picture_small();
}

/* $02342C: when $FF910E is 0, back to the title (mode 4). */
static void intro_leave(void) {
    if (sor2_r16(SCENE_TIMER) != 0u) return;
    sor2_w16(GAME_MODE, TITLE_MODE);
    sor2_w16(INTRO_STEP, 0u);
    sor2_w8(VSCROLL_DMA, 0u);
}

static void next_step(void) { sor2_w16(INTRO_STEP, (uint16_t)(sor2_r16(INTRO_STEP) + 1u)); }

/*
 * @routine $022F34
 *
 * One frame of the attract intro (game mode $24; the mode handler's call
 * at $000490). Its first call (bit 7 of $FFFC02 clear, then set) starts
 * it ($023042). Later calls count $FFFC2A and wait a frame ($001A18); a
 * button pressed on either pad ($FFFC09 | $FFFC0B, high nibble) ends the
 * intro ($FF910E cleared, then back to the title). Otherwise the four
 * objects at $FFF100 move ($0234CE) and are drawn ($020D0E), the story
 * text runs ($02391E) while $FF9110 is set, and the step $FFFC44 (the
 * table at $022F96) goes on: 0, the first colours faded in, the text on
 * and 300 frames; 1, when they have passed, the colours faded out, the
 * text and plane A cleared, the full picture ($0231BE) faded in, the
 * colour cycle on and 600 frames; 2, when they have passed, the scene
 * wait ($FF910D); 3, once the story text is done ($FF9112) and
 * $FF910E is 0, the first two objects' Y cleared, a timed fade in of
 * palette line 2 ($022FE4) and 60 frames; 4, when they have passed, the
 * first two objects' script set to $0232FA and $7A0 frames; 5, when
 * they have passed, the colour cycle off ($FF910C), the timed fade out
 * ($023014, which no route reaches: sor2_outside_slice) and $21C
 * frames; 6, when $FF910E is 0, back to the title. Its interrupt
 * masking (around $0016E0) is left out. Its caller reads no register.
 */
void sor2_intro_frame(void) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_STARTED));
    if ((flags & MODE_STARTED) == 0u) {
        intro_start();
        return;
    }
    sor2_w16(FRAME_COUNT, (uint16_t)(sor2_r16(FRAME_COUNT) + 1u));
    sor2_wait_frames(0u);
    if (((sor2_r8(PAD1_PRESSED) | sor2_r8(PAD2_PRESSED)) & ANY_BUTTON) != 0u) {
        sor2_w16(SCENE_TIMER, 0u);
        intro_leave();
        return;
    }
    for (uint32_t i = 0; i < INTRO_OBJECT_COUNT; i++) {
        const uint32_t obj = INTRO_OBJECTS + INTRO_OBJECT_SIZE * i;
        sor2_story_move_object(obj);
        sor2_build_sprites(obj);
    }
    if (sor2_r8(TEXT_ON) != 0u) sor2_story_text_frame();
    switch (sor2_r16(INTRO_STEP)) {
    case 0u: /* $0230F4 */
        sor2_fade_in(FIRST_COLOURS, FADE_OFFSET, FADE_COLOURS, FADE_DELAY);
        sor2_w16(SCENE_TIMER, FIRST_FRAMES);
        next_step();
        sor2_w8(TEXT_ON, 0xFFu);
        sor2_w16(0xFFFF9036u, 0u);
        sor2_w16(0xFFFF9010u, 0u);
        sor2_w16(0xFFFF9012u, 0u);
        sor2_story_palette();
        return;
    case 1u: /* $023136 */
        if (sor2_r16(SCENE_TIMER) != 0u) return;
        sor2_fade_out(FIRST_COLOURS, FADE_OFFSET, FADE_OUT_COLOURS, FADE_DELAY);
        sor2_story_text_clear();
        sor2_clear_plane_a();
        sor2_story_colours();
        sor2_intro_picture_full();
        sor2_fade_in(PICTURE_COLOURS, FADE_OFFSET, FADE_COLOURS, FADE_DELAY);
        sor2_w8(0xFFFFFC16u, 0u);
        sor2_w8(0xFFFF910Cu, 0u);
        sor2_w16(0xFFFF9102u, 0u);
        sor2_w16(0xFFFF9100u, 0x0Fu);
        sor2_story_palette();
        sor2_w16(0xFFFF9036u, 0u);
        sor2_w16(0xFFFF9012u, (uint16_t)(sor2_r16(0xFFFF9012u) + 1u));
        sor2_w16(SCENE_TIMER, PICTURE_FRAMES);
        next_step();
        return;
    case 2u: /* $023446 */
        if (sor2_r16(SCENE_TIMER) != 0u) return;
        sor2_w8(0xFFFF910Du, 0xFFu);
        next_step();
        return;
    case 3u: /* $02345A */
        if (sor2_r8(SCENE_WAIT) == 0u || sor2_r16(SCENE_TIMER) != 0u) return;
        sor2_w16(INTRO_OBJECTS + OBJ_Y, 0u);
        sor2_w16(INTRO_OBJECTS + INTRO_OBJECT_SIZE + OBJ_Y, 0u);
        sor2_story_fade_in_start(LAST_FADE_PERIOD, LAST_FADE_OFFSET, FADE_COLOURS, INTRO_COLOURS);
        sor2_w16(SCENE_TIMER, LAST_FADE_FRAMES);
        next_step();
        return;
    case 4u: /* $02349E */
        if (sor2_r16(SCENE_TIMER) != 0u) return;
        for (uint32_t obj = INTRO_OBJECTS; obj < INTRO_OBJECTS + 2u * INTRO_OBJECT_SIZE; obj += INTRO_OBJECT_SIZE)
            sor2_w32(obj + OBJ_ANIM, LAST_ANIM);
        for (uint32_t obj = INTRO_OBJECTS; obj < INTRO_OBJECTS + 2u * INTRO_OBJECT_SIZE; obj += INTRO_OBJECT_SIZE)
            sor2_w16(obj + OBJ_ANIM_FIRST, sor2_be16(sor2_data(LAST_ANIM, 2u)));
        sor2_w16(SCENE_TIMER, LAST_ANIM_FRAMES);
        next_step();
        return;
    case 5u: /* $022FB2 */
        if (sor2_r16(SCENE_TIMER) != 0u) return;
        sor2_w8(0xFFFF910Cu, 0xFFu);
        /* $023014, the story's timed fade out (D1 $801E, D6 0, D7 $1F,
         * A6 $027A30): no route runs it (the routes leave the intro
         * first). */
        sor2_outside_slice(0x023014u);
        sor2_w16(SCENE_TIMER, END_FRAMES);
        next_step();
        return;
    case 6u:
        intro_leave();
        return;
    default:
        sor2_outside_slice(0x022F94u); /* a jump past the table */
        return;
    }
}
