/*
 * The flow between a stage's areas (M2.2b): the players walking in freely
 * ($008790, $0087A8), the area end that walks them off the screen
 * ($008452, $00845C), the area dispatcher at an area's end ($008188),
 * the next area's set-up ($00910C, its handlers and their shared tail)
 * and the fade in that ends it ($0088C4).
 */
#include "sor2_game.h"

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    BUTTONS1 = 0xFFFFFC6Eu,     /* word: player 1's buttons for the frame */
    BUTTONS2 = 0xFFFFFC70u,     /* word: player 2's */
    GAME_MODE = 0xFFFFFC18u,    /* word: 2, the duel */
    STAGE = 0xFFFFFC42u,        /* word: the stage, a word offset */
    AREA = 0xFFFFFC44u,         /* word: the area, a word offset */
    SCRIPT_TIMER = 0xFFFFFA40u, /* word: the stage script's timer */
    SCRIPT_FLAGS = 0xFFFFFA5Eu, /* byte: bit 4, the timer's warning sounded */
    AREA_DONE = 0xFFFFFC4Au,    /* byte: nonzero at an area's end */
    TIMER = 0xFFFFFC3Cu,        /* word: the stage timer, BCD */
    TIMER_FRAMES = 0xFFFFFC3Eu, /* byte */
    FADING = 0xFFFFFC3Fu,       /* byte: $FF while a fade runs */
    FADE_LEVEL = 0xFFFFFC30u,   /* word: the darkening level, 7 down to 0 */
    FADE_SAVE_D6 = 0xFFFFFC36u, /* word: the caller's D6 */
    FADE_SAVE_D7 = 0xFFFFFC38u, /* word: the caller's D7 */
    FADE_SAVE_A6 = 0xFFFFFC32u, /* long: the caller's A6 */
    FADE_WAIT = 0xFFFFFC3Au,    /* word: frames to the next level */
    PLAYER2_KIND = 0xFFFFF00Cu, /* word: player 2's character */
    PALETTE_RAM = 0xFFFFFC68u,  /* the first colour, from work RAM */
    PALETTE_HUD = 0x00A5E2u,    /* fifteen HUD colours */
    PALETTE_DUEL = 0x01090Au,   /* longs by character: the duel's second palette */
    AREA_PALETTES = 0x00983Cu,  /* by stage, then by area: word offsets to the palettes */
    DMA_BUSY = 0xFFFFFC54u,     /* byte: bit 0, a graphics DMA queued for VBlank */
    DMA_KIND = 0xFFFFFC55u,     /* byte: the area's planes swapped */
    DMA_CMD = 0xFFFFFC56u,      /* long: the DMA's VDP command */
    DMA_REGS = 0xFFFFFC5Au,     /* long: its length registers */
    UNPACKED = 0xFFFFA900u,     /* the unpacked tiles the DMA sends */
    TILES_A = 0x0094B2u,        /* per area: an LZ stream of tiles for VRAM $0000 */
    TILES_B = 0x0095E0u,        /* per area: tiles for VRAM $2300 */
    TILES_RAM = 0x00970Eu,      /* per area: a stream unpacked to $FF0000 */
    AREA_RECORDS = 0x009384u,   /* per area: the planes' blocks, map width, planes swapped */
};

/* $0087A8 (sor2_walk_in_frame), returning the D2 it leaves as the camera
 * and the background return it (sor2_left_t; `d2` as the item pass
 * leaves it, which is not modelled: the caller's), or `d2` in the duel. */
static uint32_t walk_in_frame_d2(uint8_t d3, uint32_t d2);

/* The area's tables: table + stage (+ the signed word there), + area (+ the
 * signed word there): LEA 0(A0,D0.W),A0; ADDA.W (A0),A0, twice. */
static inline uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }
static uint32_t follow(uint32_t at) { return at + sx16(sor2_be16(sor2_data(at, 2u))); }
/* A 4-byte record of the area: table + stage (+ the signed word there) +
 * 2 * area. */
static uint32_t area_record(uint32_t table) {
    return follow(table + sx16(sor2_r16(STAGE))) + sx16((uint16_t)(sor2_r16(AREA) * 2u));
}
static uint32_t by_area(uint32_t table) {
    const uint32_t stage = follow(table + sx16(sor2_r16(STAGE)));
    return follow(stage + sx16(sor2_r16(AREA)));
}

/* $0087A8 with the D6, A6 and D2 it gets, returning the D6, A6 and D2 it
 * leaves (the players' state handlers', $00B44E, and the camera's and
 * background's; the ones it gets when they set none). */
static sor2_left_t walk_in_frame_left(uint8_t d3, uint32_t d2, uint32_t a6, uint16_t d6) {
    if (sor2_r16(GAME_MODE) == 2u) return (sor2_left_t){d3, d6, 0u, a6, d2, 0u};
    uint16_t d7;
    d6 = sor2_player_tick_free_d6(PLAYER1, PLAYER2, sor2_r16(BUTTONS1), d3, d6, &d7);
    d3 = sor2_life_step(PLAYER1, d3);
    d6 = sor2_player_tick_free_d6(PLAYER2, PLAYER1, sor2_r16(BUTTONS2), d3, d6, &d7);
    d3 = sor2_life_step(PLAYER2, d3);
    sor2_item_pass(d3);
    const sor2_left_t left = sor2_scroll_camera((sor2_left_t){d3, d6, d7, a6, d2, SOR2_LOOSE_D2});
    const uint16_t stage = sor2_r16(STAGE), area = sor2_r16(AREA);
    if (stage == 2u && area == 8u) return left;
    if (stage == 6u && area == 0x12u) return left;
    return sor2_scroll_background(left);
}

static uint32_t walk_in_frame_d2(uint8_t d3, uint32_t d2) { return walk_in_frame_left(d3, d2, 0u, 0u).d2; }

/* $008790 (sor2_walk_in_start), returning the D6, A6 and D2 $0087A8 leaves. */
static sor2_left_t walk_in_start_left(uint8_t d3, uint32_t d2, uint32_t a6, uint16_t d6) {
    sor2_w32(0xFFFFFC60u, 0u);
    sor2_w16(PLAYER1 + 0xAEu, 0x10u);
    sor2_w8(PLAYER1 + 0x58u, 0u);
    sor2_w16(PLAYER2 + 0xAEu, 0x10u);
    sor2_w8(PLAYER2 + 0x58u, 0u);
    return walk_in_frame_left(d3, d2, a6, d6);
}

static uint32_t walk_in_start_d2(uint8_t d3, uint32_t d2) { return walk_in_start_left(d3, d2, 0u, 0u).d2; }

/*
 * @routine $0087A8
 *
 * The frame while the players walk in freely, unless the game is the duel
 * ($FFFC18 = 2): each player's frame ($00B44E: player 1 with player 2 as
 * the other and the buttons $FFFC6E, then player 2 with $FFFC70), each
 * followed by its shown life ($0077D4), the items ($010AF0), the camera
 * ($00385C) and, except in stage 2 area 8 and stage 6 area $12, the
 * background ($003162, which the original jumps to). `d3` is the caller's
 * D3.B, which the state handlers take for the hit test; $0077D4 leaves
 * the next one. Its callers ($00A54A, $008488, $00865E, and $008790,
 * which falls into it) read no register it leaves but the walk-off
 * ($00845C), which leaves D2 to the next area's set-up: walk_in_frame_d2.
 */
void sor2_walk_in_frame(uint8_t d3) {
    (void)walk_in_frame_d2(d3, 0u);
}

/*
 * @routine $008790
 *
 * As $0087A8 (which it falls into), after $FFFC60 (a long) cleared and,
 * for each player, +$AE = $10 and the byte +$58 cleared.
 */
void sor2_walk_in_start(uint8_t d3) {
    (void)walk_in_start_d2(d3, 0u);
}

/*
 * The shared ending at $008512 (as in $008510, sor2_end_area.c): the
 * screen faded out ($008812, with the D6, D7 and A6 it gets), $FFF100 to
 * $FFFBFF cleared, and the stage script's state at $FFFA40 set.
 */
static uint32_t end_fade_clear(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    d2 = sor2_screen_fade_out(d6, d7, a6, d2);
    for (uint32_t i = 0; i < 0x2C0u; i++) sor2_w32(0xFFFFF100u + 4u * i, 0u);
    sor2_w16(SCRIPT_TIMER + 0x0Au, 0x05A0u);
    sor2_w16(SCRIPT_TIMER + 0x0Cu, 0x009Cu);
    sor2_w16(SCRIPT_TIMER + 0x0Eu, 0u);
    sor2_w16(SCRIPT_TIMER + 0x10u, 0xFFFFu);
    sor2_w16(SCRIPT_TIMER + 0x02u, 0x0100u);
    sor2_w16(SCRIPT_TIMER + 0x06u, 0x0050u);
    sor2_w8(SCRIPT_TIMER + 0x1Eu, 0u);
    return d2;
}

/*
 * @routine $00845C
 *
 * An area's end that walks the players off: their health topped up
 * ($0084C0), then 181 frames ($001A18 with 0, then each player's mark,
 * $008496: player 1 in $FFFC6E, player 2 in $FFFC70; then $008790 with
 * the caller's D3.B `d3`), then the ending at $008512: the screen faded
 * out and the objects cleared.
 *
 * $008812 keeps the D6.W, D7.W and A6 it gets at $FFFC32-$FFFC39. Here
 * they are what $008790's callees leave. D7.W is player 2's buttons word
 * $FFFC70 (loaded for $00B44E; the held states mask it, $00C8E2). A6
 * and D6.W are the last frame's $001A18's
 * (A6 $FFEC80, or $FFEC86 with no sprite queued, as at stage 4 area 6 on
 * 2p-ab-brawl; D6.W $FFFF from the object pass) as the players' state
 * handlers ($00B44E), the camera and the background change or pass them
 * on ($0000 at stage $0A area 2 on 2p-ab-brawl; M2.2c-host). Nothing reads them before $001824 or $001884 writes them again.
 *
 * It returns the D2 it leaves (`d2`, the dispatcher's, through each
 * frame's wait, camera and background, and the fade's waits), whose upper
 * word the next area's set-up reads ($00910C). What the players' and the
 * items' handlers leave in D2 is not modelled (as in the stage frame).
 * The dispatcher $0081FA reads no other register it leaves.
 */
uint32_t sor2_area_walk_off(uint8_t d3, uint32_t d2) {
    (void)sor2_end_health();
    uint32_t a6 = 0u;
    uint16_t d6 = 0u, d7 = 0u;
    for (unsigned i = 0; i <= 0xB4u; i++) {
        const sor2_left_t w = sor2_wait_frames_left(0u, (sor2_left_t){0u, d6, 0u, 0u, d2, 0u});
        (void)sor2_mark_player(PLAYER1, BUTTONS1);
        (void)sor2_mark_player(PLAYER2, BUTTONS2);
        const sor2_left_t left = walk_in_start_left(d3, w.d2, w.a6, w.d6);
        d2 = left.d2;
        a6 = left.a6;
        d6 = left.d6;
        d7 = left.d7;
    }
    return end_fade_clear(d6, d7, a6, d2);
}

/*
 * @routine $008452
 *
 * As $00845C (which it falls into), after the sound request 1 (D1 = 0).
 */
uint32_t sor2_area_walk_off_sound(uint8_t d3, uint32_t d2) {
    sor2_sound_request(1u);
    return sor2_area_walk_off(d3, d2);
}

/*
 * @routine $0088C4
 *
 * Fade the screen in: $FFFC30 = 7 and the caller's D6, D7 and A6 (`d6`,
 * `d7`, `a6`) kept at $FFFC36, $FFFC38 and $FFFC32. At each level, from
 * 7 down to 0: five frames ($001A18 with 0, $FFFC3A from 4 down past 0),
 * the palette buffer ($0018D0) darkened by the level (the colour at
 * $FFFC68 at offset 0, the fifteen HUD colours at $00A5E2 at offset 2, in
 * the duel player 2's character palette at $20, the area's palette at
 * $40), the camera ($00385C) and the background ($003162). Its caller
 * ($00A508) reads no register it leaves.
 */
void sor2_area_fade_in(uint16_t d6, uint16_t d7, uint32_t a6) {
    sor2_w16(FADE_LEVEL, 7u);
    sor2_w16(FADE_SAVE_D6, d6);
    sor2_w16(FADE_SAVE_D7, d7);
    sor2_w32(FADE_SAVE_A6, a6);
    do {
        sor2_w16(FADE_WAIT, 4u);
        do {
            sor2_wait_frames(0u);
            sor2_w16(FADE_WAIT, (uint16_t)(sor2_r16(FADE_WAIT) - 1u));
        } while ((sor2_r16(FADE_WAIT) & 0x8000u) == 0u);
        sor2_fade_palette(PALETTE_RAM, 0u, sor2_r16(FADE_LEVEL), 0u);
        sor2_fade_palette(PALETTE_HUD, 2u, sor2_r16(FADE_LEVEL), 0x0Eu);
        if (sor2_r16(GAME_MODE) == 2u) {
            const uint16_t k = (uint16_t)(sor2_r16(PLAYER2_KIND) * 2u);
            sor2_fade_palette(sor2_be32(sor2_data(PALETTE_DUEL + sx16(k), 4u)), 0x20u,
                              sor2_r16(FADE_LEVEL), 0x0Fu);
        }
        sor2_fade_palette(by_area(AREA_PALETTES), 0x40u, sor2_r16(FADE_LEVEL), 0x1Fu);
        (void)sor2_scroll_background(sor2_scroll_camera((sor2_left_t){0u, 0u, 0u, 0u, 0u, SOR2_LOOSE_D2}));
        sor2_w16(FADE_LEVEL, (uint16_t)(sor2_r16(FADE_LEVEL) - 1u));
    } while ((sor2_r16(FADE_LEVEL) & 0x8000u) == 0u);
}

/* A frame ($001A18 with 0) and the D2 it leaves (`d2` before it): the
 * object pass's linked placement may set its upper word. */
static uint32_t frame_d2(uint32_t d2) {
    return sor2_wait_frames_left(0u, (sor2_left_t){0u, 0u, 0u, 0u, d2, 0u}).d2;
}

/* Frames until VBlank has sent the queued graphics DMA, returning D2. */
static uint32_t wait_dma_d2(uint32_t d2) {
    do {
        d2 = frame_d2(d2);
    } while ((sor2_r8(DMA_BUSY) & 1u) != 0u);
    return d2;
}

/* sor2_area_load_tiles, returning D2 ($0030C0 keeps it). */
static uint32_t load_tiles_d2(uint32_t src, uint32_t cmd, uint32_t regs, uint32_t d2) {
    (void)sor2_decompress(src, UNPACKED);
    d2 = frame_d2(d2);
    sor2_w32(DMA_CMD, cmd);
    sor2_w32(DMA_REGS, regs);
    sor2_w8(DMA_BUSY, (uint8_t)(sor2_r8(DMA_BUSY) | 1u));
    return frame_d2(d2);
}

/* Frames ($001A18 with 0) until VBlank has sent the queued graphics DMA
 * (also the area handlers' in sor2_area_setups.c). */
void sor2_area_wait_dma(void) {
    (void)wait_dma_d2(0u);
}

/* Unpack the LZ stream at `src` to $FFA900, a frame, then queue its DMA
 * (the command `cmd`, the length registers `regs`) and a frame more. */
void sor2_area_load_tiles(uint32_t src, uint32_t cmd, uint32_t regs) {
    (void)load_tiles_d2(src, cmd, regs, 0u);
}

/* One of the area's two plane maps: the block (the byte at `map`) of the
 * stage's blocks ($004092) drawn as 32 x 32 cells at `cmd`, then the next
 * block (the byte at `map` + 1) beside it. */
static void draw_plane(uint32_t lists, uint32_t cmd) {
    uint32_t map = follow(lists + sx16(sor2_r16(STAGE)));
    map += sx16(sor2_be16(sor2_data(map + sx16(sor2_r16(AREA)), 2u)));
    for (unsigned half = 0; half < 2u; half++) {
        const uint32_t n = (uint32_t)*sor2_data(map + half, 1u) << 2;
        const uint32_t cells = sor2_be32(sor2_data(0x004092u + n, 4u));
        (void)sor2_draw_tile_map(cells, cmd + (half != 0u ? 0x00400000u : 0u), 0x1Fu, 0x1Fu);
    }
}

/* The players walk in until neither is marked, then 31 frames of camera
 * and background: the end of $00A482. */
static void walk_in(uint8_t d3) {
    bool marked;
    do {
        sor2_wait_frames(0u);
        marked = false;
        sor2_w8(BUTTONS1, 0u);
        if ((int16_t)sor2_r16(PLAYER1 + 0x20u) < 0x48) marked |= sor2_mark_player(PLAYER1, BUTTONS1);
        sor2_w8(BUTTONS2, 0u);
        if ((int16_t)sor2_r16(PLAYER2 + 0x20u) < 0x38) marked |= sor2_mark_player(PLAYER2, BUTTONS2);
        sor2_walk_in_start(d3);
    } while (marked);
    for (unsigned i = 0; i <= 0x1Eu; i++) {
        sor2_wait_frames(0u);
        (void)sor2_scroll_background(sor2_scroll_camera((sor2_left_t){0u, 0u, 0u, 0u, 0u, SOR2_LOOSE_D2}));
    }
}

/*
 * The shared tail at $00A482 (the area handlers $00997C, $009A16 and
 * $009A82 jump to it): the scroll positions cleared (in the duel the
 * camera X $FFA0), the last column and row drawn set to them, $FFFC3F set
 * and $FFFCFD cleared; each player not yet in play (+$00 below $34) enters
 * ($007EF6); the enemies' first pass ($00DD76); $FFFC3F cleared; the fade
 * in ($0088C4) with the registers $00910C set; $FFFCFD set; the players
 * walk in.
 */
void sor2_area_start_tail(uint8_t d3, uint32_t palette) {
    sor2_w32(0xFFFFFC1Eu, 0u);
    sor2_w32(0xFFFFFC26u, 0u);
    sor2_area_start_tail_a48a(d3, palette);
}

/* $00A48A, inside the tail: from the clearing of $FFFC1A and $FFFC22 on
 * ($00A17A jumps here, its $FFFC1E and $FFFC26 set). */
void sor2_area_start_tail_a48a(uint8_t d3, uint32_t palette) {
    sor2_w32(0xFFFFFC1Au, 0u);
    sor2_w32(0xFFFFFC22u, 0u);
    sor2_area_start_tail_a492(d3, palette);
}

/* $00A492, inside the tail: from the duel's camera X on ($00A220 jumps
 * here, its scroll positions set). */
void sor2_area_start_tail_a492(uint8_t d3, uint32_t palette) {
    if (sor2_r16(GAME_MODE) == 2u) sor2_w32(0xFFFFFC22u, 0xFFA00000u);
    sor2_w8(FADING, 0xFFu);
    sor2_w8(0xFFFFFCFDu, 0u);
    sor2_w16(0xFFFFFC80u, sor2_r16(0xFFFFFC1Au));
    sor2_w16(0xFFFFFC82u, sor2_r16(0xFFFFFC1Eu));
    sor2_w16(0xFFFFFC84u, sor2_r16(0xFFFFFC22u));
    sor2_w16(0xFFFFFC86u, sor2_r16(0xFFFFFC26u));
    sor2_w16(0xFFFFFC4Eu, 0u);
    sor2_w16(0xFFFFFC64u, 0u);
    if (sor2_r16(PLAYER1) < 0x34u) sor2_player_next_area(PLAYER1);
    if (sor2_r16(PLAYER2) < 0x34u) sor2_player_next_area(PLAYER2);
    sor2_enemy_pass_start(d3);
    sor2_w8(FADING, 0u);
    if (sor2_r16(GAME_MODE) == 2u) sor2_duel_marks();
    sor2_area_fade_in(0x40u, 0x1Fu, palette);
    sor2_w8(0xFFFFFCFDu, 0xFFu);
    walk_in(d3);
}

/*
 * @routine $00910C
 * @inside $00997C @inside $009A0E @inside $009A16 @inside $009A82 (handlers
 * of the $009382 table lifted as this switch's cases)
 *
 * The next area's set-up: $FFFCC9 cleared; for each of the three tile
 * tables ($0094B2, $0095E0: unpacked to $FFA900 and sent by DMA with
 * their commands; $00970E: unpacked to $FF0000), after the DMA queued
 * before is sent, the area's stream (when its long is not 0). The area's
 * record in $009384 (+0, +1 the planes' blocks; +2 the map width $FFFC2C
 * and bit 7 to $FFFC5E; +3 to $FFFC55, which swaps the planes' commands
 * $FFFC78 and $FFFC7C), the two planes drawn (with interrupts masked;
 * left out), $FFFC16 and $FFFC06 cleared, then the area's handler from
 * $0098DC with A6 = the area's palette ($00983C), D5.W = 0, D6.W = $40 and
 * D7.W = $1F. Stage 0's handlers: $00997C (the stage start: its tiles,
 * the sound $0100, the stage title $00907C, $FFFC68 cleared), $0099F0
 * (sor2_script_area_palette), $009A0E ($FFFA40 = $E0), $009A16 (tiles,
 * the sound $0103) and $009A82 (the sound $0112, tiles); the three with
 * tiles go on to the shared tail ($00A482,
 * sor2_area_start_tail). Others are
 * outside the slice. `d3` is the caller's D3.B, for the enemies' and
 * players' handlers. `d2` is the caller's D2: its upper word reaches the
 * handlers that fill $FF9800 with D2 ($009BD4, $009DAC, $009F2A, $00A34C,
 * $00A3A6) unless a linked placement ($01101A) in the frame waits here
 * sets it; D2.W is the record's map width (the MOVE.B and ANDI.W at
 * $009224), then $FFFF once a plane is drawn ($0017D0's DBRA). Its
 * callers ($0061C8, $007E8C, $0108FA, and $008188, which jumps here)
 * read no register it leaves.
 */
void sor2_area_setup(uint8_t d3, uint32_t d2) {
    sor2_w8(0xFFFFFCC9u, 0u);
    d2 = wait_dma_d2(d2);
    uint32_t src = sor2_be32(sor2_data(area_record(TILES_A), 4u));
    if (src != 0u) d2 = load_tiles_d2(src, 0x40000000u, 0x94189300u, d2);
    d2 = wait_dma_d2(d2);
    src = sor2_be32(sor2_data(area_record(TILES_B), 4u));
    if (src != 0u) d2 = load_tiles_d2(src, 0x63000000u, 0x94069380u, d2);
    d2 = wait_dma_d2(d2);
    src = sor2_be32(sor2_data(area_record(TILES_RAM), 4u));
    sor2_lz_t ram = {0u, 0u}; /* A1 after it, which $009CBE reads */
    if (src != 0u) ram = sor2_decompress(src, 0xFFFF0000u);

    const uint32_t rec = area_record(AREA_RECORDS);
    const uint8_t *r = sor2_data(rec, 4u);
    d2 = (d2 & 0xFFFF0000u) | (uint32_t)(r[2] & 0x7Fu);
    if (r[0] != 0u || r[1] != 0u) d2 |= 0xFFFFu;
    sor2_w16(0xFFFFFC2Cu, (uint16_t)(r[2] & 0x7Fu));
    sor2_w8(0xFFFFFC5Eu, (uint8_t)(r[2] & 0x80u));
    sor2_w8(0xFFFFFC5Fu, 0u);
    sor2_w32(0xFFFFFC78u, 0x40000003u);
    sor2_w32(0xFFFFFC7Cu, 0x60000003u);
    sor2_w8(DMA_KIND, r[3]);
    if (r[3] != 0u) {
        sor2_w32(0xFFFFFC7Cu, 0x40000003u);
        sor2_w32(0xFFFFFC78u, 0x60000003u);
    }
    if (r[0] != 0u) draw_plane(0x003DE4u, sor2_r32(0xFFFFFC7Cu));
    if (r[1] != 0u) draw_plane(0x003DF6u, sor2_r32(0xFFFFFC78u));
    sor2_w8(0xFFFFFC16u, 0u);
    sor2_w16(0xFFFFFC06u, 0u);

    const uint32_t palette = by_area(AREA_PALETTES);
    const uint32_t handler = by_area(0x0098DCu);
    switch (handler) {
    case 0x00997Cu:
        sor2_w8(0xFFFFFC40u, 0u);
        sor2_w8(0xFFFFFC41u, 0u);
        sor2_area_wait_dma();
        sor2_area_load_tiles(0x106AE0u, 0x77E00002u, 0x94049310u);
        sor2_sound_request(0x0100u);
        sor2_stage_title();
        sor2_w16(0xFFFFFC68u, 0u);
        sor2_area_start_tail(d3, palette);
        break;
    case 0x0099F0u:
        sor2_script_area_palette(palette, 0x40u, 0u, 0x1Fu);
        break;
    case 0x009A0Eu:
        sor2_w16(SCRIPT_TIMER, 0x00E0u);
        break;
    case 0x009A16u:
        sor2_w8(0xFFFFFC40u, 0u);
        sor2_w8(0xFFFFFC41u, 0u);
        sor2_area_wait_dma();
        sor2_area_load_tiles(0x107068u, 0x77E00002u, 0x94049310u);
        sor2_sound_request(0x0103u);
        sor2_area_start_tail(d3, palette);
        break;
    case 0x009A82u:
        sor2_w8(0xFFFFFC40u, 0u);
        sor2_w8(0xFFFFFC41u, 0u);
        sor2_sound_request(0x0112u);
        sor2_area_wait_dma();
        sor2_area_load_tiles(0x107478u, 0x77E00002u, 0x94049310u);
        sor2_area_start_tail(d3, palette);
        break;
    case 0x0099FCu: sor2_area_setup_0099fc(); break;
    case 0x009AEEu: sor2_area_setup_009aee(d3, palette); break;
    case 0x009B6Eu: sor2_area_setup_009b6e(); break;
    case 0x009B76u: sor2_area_setup_009b76(palette); break;
    case 0x009BA6u: sor2_area_setup_009ba6(); break;
    case 0x009BBAu: sor2_area_setup_009bba(); break;
    case 0x009BCCu: sor2_area_setup_009bcc(); break;
    case 0x009C28u: sor2_area_setup_009c28(d3, palette); break;
    case 0x009C9Cu: sor2_area_setup_009c9c(d3, palette); break;
    case 0x009CBEu: sor2_area_setup_009cbe(d3, palette, ram.dst); break;
    case 0x009D5Au: sor2_area_setup_009d5a(d3, palette); break;
    case 0x009D88u: sor2_area_setup_009d88(d3, palette); break;
    case 0x009DF4u: sor2_area_setup_009df4(d3, palette); break;
    case 0x009E68u: sor2_area_setup_009e68(d3, palette); break;
    case 0x009ED4u: sor2_area_setup_009ed4(d3, palette); break;
    case 0x009F26u: sor2_area_setup_009f26(d3, palette); break;
    case 0x009FBEu: sor2_area_setup_009fbe(); break;
    case 0x009FC6u: sor2_area_setup_009fc6(d3, palette); break;
    case 0x00A03Au: sor2_area_setup_00a03a(d3, palette); break;
    case 0x00A0AEu: sor2_area_setup_00a0ae(); break;
    case 0x00A0B6u: sor2_area_setup_00a0b6(); break;
    case 0x00A0B8u: sor2_area_setup_00a0b8(d3, palette); break;
    case 0x00A0DAu: sor2_area_setup_00a0da(d3, palette); break;
    case 0x00A0ECu: sor2_area_setup_00a0ec(d3, palette); break;
    case 0x00A0F0u: sor2_area_setup_00a0f0(d3, palette); break;
    case 0x00A17Au: sor2_area_setup_00a17a(d3, palette); break;
    case 0x00A1AAu: sor2_area_setup_00a1aa(d3, palette); break;
    case 0x00A220u: sor2_area_setup_00a220(d3, palette); break;
    case 0x00A252u: sor2_area_setup_00a252(); break;
    case 0x00A266u: sor2_area_setup_00a266(); break;
    case 0x00A278u: sor2_area_setup_00a278(d3, palette); break;
    case 0x00A2A0u: sor2_area_setup_00a2a0(d3, palette); break;
    case 0x00A2CCu: sor2_area_setup_00a2cc(d3, palette, ram.dst); break;
    case 0x00A322u: sor2_area_setup_00a322(d3, palette); break;
    case 0x00A3FAu: sor2_area_setup_00a3fa(d3, palette); break;
    case 0x00A43Au: sor2_area_setup_00a43a(d3, palette); break;
    case 0x00A3A6u: sor2_area_setup_00a3a6(d3, palette, d2); break;
    case 0x00A34Cu: sor2_area_setup_00a34c(d3, palette, d2); break;
    case 0x009F2Au: sor2_area_setup_009f2a(d3, palette, d2); break;
    case 0x009DACu: sor2_area_setup_009dac(d3, palette, d2); break;
    case 0x009BD4u: sor2_area_setup_009bd4(d3, palette, d2); break;
    default:
        sor2_outside_slice(handler);
        break;
    }
}

/*
 * @routine $008188
 *
 * The stage script's timer and the area's end, once a frame. While the
 * timer $FFFA40 runs it counts down; at counts with bit 3 or 4 set, bit 4
 * of $FFFA5E is set and, the first time, the sound $0439 requested (the
 * original jumps to the driver, D1 = 0). Otherwise bit 4 of $FFFA5E is
 * cleared and, at an area's end ($FFFC4A set): the area's end handler
 * from $0081B2 (stage 0: $00839C, $008506, $008452, $00897E; later
 * stages also $00839E, $00845C, $008510, $008976, $00841A, $008550,
 * $008626) with the caller's D6.W, D7.W and A6 (`d6`, `d7`,
 * `a6`) and D3.B (`d3`); the timer $FFFC3C = $9900 and $FFFC3E cleared,
 * drawn ($001CA6); $FFFC4A cleared; the next area (+2), or the next
 * stage's first, and its set-up ($00910C, which the original jumps to).
 * After the last stage ($10) the game's end at $008234 (sor2_game_end,
 * with `d3`). `d2` is the caller's D2: the set-up gets it as the end
 * handler leaves it (the fades' and walk-off's frame waits, the letters
 * of the stage clear: sor2_end_fade, sor2_area_walk_off,
 * sor2_stage_clear); $001CA6 writes no D2 long. The other end handlers
 * lead to set-ups that read no D2, and pass `d2` on. Its callers
 * ($0076AC, $005E26) read no register it leaves.
 */
void sor2_area_flow(uint8_t d3, uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    if (sor2_r16(SCRIPT_TIMER) != 0u) {
        const uint16_t t = (uint16_t)(sor2_r16(SCRIPT_TIMER) - 1u);
        sor2_w16(SCRIPT_TIMER, t);
        if ((t & 0x18u) != 0u) {
            const uint8_t f = sor2_r8(SCRIPT_FLAGS);
            sor2_w8(SCRIPT_FLAGS, (uint8_t)(f | 0x10u));
            if ((f & 0x10u) == 0u) sor2_sound_request(0x0439u);
            return;
        }
    }
    sor2_w8(SCRIPT_FLAGS, (uint8_t)(sor2_r8(SCRIPT_FLAGS) & ~0x10u));
    if (sor2_r8(AREA_DONE) == 0u) return;
    const uint32_t handler = by_area(0x0081B2u);
    switch (handler) {
    case 0x00839Cu: sor2_area_end_none(); break;
    case 0x008506u: d2 = sor2_end_fade_sound(d6, d7, a6, d2); break;
    case 0x008452u: d2 = sor2_area_walk_off_sound(d3, d2); break;
    case 0x00897Eu: d2 = sor2_stage_clear(); break;
    case 0x008976u: d2 = sor2_stage_clear_last(); break;
    case 0x00839Eu: sor2_area_end_heal(); break;
    case 0x00845Cu: d2 = sor2_area_walk_off(d3, d2); break;
    case 0x008510u: d2 = sor2_end_fade(d6, d7, a6, d2); break;
    case 0x00841Au: sor2_area_end_glide(d3); break;
    case 0x008550u: sor2_area_end_line_up(d3); break;
    case 0x008626u: sor2_area_end_walk_out(d3); break;
    default: sor2_outside_slice(handler); break;
    }
    sor2_w16(TIMER, 0x9900u);
    sor2_w8(TIMER_FRAMES, 0u);
    sor2_draw_timer();
    sor2_w8(AREA_DONE, 0u);
    sor2_w16(AREA, (uint16_t)(sor2_r16(AREA) + 2u));
    const uint16_t areas = sor2_be16(sor2_data(0x0081C6u + sx16(sor2_r16(STAGE)), 2u));
    if (sor2_r16(AREA) != areas) {
        sor2_area_setup(d3, d2);
        return;
    }
    sor2_w16(AREA, 0u);
    sor2_w16(STAGE, (uint16_t)(sor2_r16(STAGE) + 2u));
    if (sor2_r16(STAGE) != 0x10u) {
        sor2_area_setup(d3, d2);
        return;
    }
    sor2_game_end(d3);
}
