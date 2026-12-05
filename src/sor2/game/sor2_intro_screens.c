/*
 * The attract intro's screens (game mode $24, M2.2b): its graphics,
 * pictures and objects, loaded between frames. Each load goes through
 * $00F6D0 (sor2_load_graphics), whose first act is a frame wait: a replay
 * of these routines ends there, so host parity checks that the wait comes
 * first, and the work after it through the callees' own specs. Their
 * interrupt masking (ORI #$0700,SR around the map writes) is left out.
 */
#include "sor2_game.h"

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
