/*
 * The attract demo's frame (M2.2c): the main loop's mode handler while
 * the gameplay demo plays ($005DB4, mode $08 of the table at $00118C).
 * On its first call the demo's set-up (the stage's, $007BD8, with the
 * demo's players, stage and recorded pads); then once a frame start on
 * either pad ends it (back to the title), else the players, enemies,
 * items, camera, background and area flow, and the timer, as the stage
 * frame ($00762C, sor2_stage_frame.c). The pads come from the recorded
 * streams ($00089E, sor2_demo_input) while $FFFD10 is set; a stream's end
 * sets the next mode $28. Port writes go through sor2_vdp_* and
 * sor2_dev_write in the original's order and sizes; the Z80 bus grant and
 * the version register are read through sor2_dev_read. The interrupt
 * masking around the set-up's DMAs (ORI #$0700,SR; MOVE SR,-(A7) ...
 * MOVE (A7)+,SR) is left out.
 *
 * Registers: as in the stage frame (see sor2_stage_frame.c's comment).
 * The frame's time over jumps into the stage frame's ($007986-$007A78);
 * that tail is copied here (time_over, play_objects).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte: bit 7 set once the demo is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u, /* word: the main loop's next mode */
    MODE_TITLE = 0x0004u,
    DEMO_PLAYING = 0xFFFFFD10u, /* byte: the pads come from the demo's streams */
    DEMO_INDEX = 0xFFFFFD28u,  /* word: the demo's offset in its tables (always 0 here) */
    DEMO_STATE1 = 0xFFFFFD20u, /* buttons, frames left, word offset; pad 2 at $FD24 */
    DEMO_STATE2 = 0xFFFFFD24u,
    DEMO_STREAMS1 = 0x0011E6u, /* longs: each demo's pad 1 stream */
    DEMO_STREAMS2 = 0x001206u,
    DEMO_LIVES = 0x0060B6u,    /* word pairs: player 2's lives, the stage word */
    DEMO_KINDS = 0x0060D6u,    /* word pairs: the players' characters */
    FRAMES = 0xFFFFFC2Au,      /* word: frames played */
    TIMER = 0xFFFFFC3Cu,       /* two BCD bytes: seconds, then frames */
    TIMER_STOP = 0xFFFFFC3Eu,  /* byte: the timer is stopped */
    TIMER_STEP = 0x005E64u,    /* two BCD bytes subtracted a frame: 0001 */
    P1 = 0xFFFFEF00u,
    P2 = 0xFFFFF000u,
    P1_BUTTONS = 0xFFFFFC6Eu,  /* word */
    P2_BUTTONS = 0xFFFFFC70u,  /* word */
    P1_PRESSED = 0xFFFFFC09u,  /* byte: bit 7 start */
    P2_PRESSED = 0xFFFFFC0Bu,
    OBJ_STATE = 0x00u,         /* word */
    OBJ_KIND = 0x0Cu,          /* word: the character */
    OBJ_LIFE = 0x80u,          /* word */
    OBJ_LIVES = 0x82u,         /* word: negative, out of the game */
    OBJ_NAME = 0x78u,          /* eight bytes */
    STATE_PLAYING = 0x36u,     /* a state below it runs the timer */
    SCRIPT = 0xFFFFFA40u,      /* the stage script's object */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,
    MODE2_DMA = 0x10u,
    VERSION = 0xA10001u,
    VERSION_EXPORT = 0x80u,
    Z80_BUS = 0xA11100u,
    STAGE_TILES = 0x1BBE80u,
    HUD_MAP = 0x00A59Eu,
    HUD_COLOURS = 0x00A5E0u,
    FACES = 0x006D22u,         /* longs: a character's 64-word face tiles */
    NAMES = 0x0073B2u,         /* eight bytes a character; Japan's fourth at + $20 */
    BLANK_TILE = 0x0780u,
};

/* The 68000's SBCD on one byte: dst - src - *x in BCD; *x becomes the
 * decimal borrow (as in sor2_stage_frame.c). */
static uint8_t bcd_sub(uint8_t dst, uint8_t src, unsigned *x) {
    const int lo = (int)(dst & 0x0Fu) - (int)(src & 0x0Fu) - (int)*x;
    int res = (int)(dst & 0xF0u) - (int)(src & 0xF0u) + lo;
    if (lo < 0) res -= 6;
    *x = res < 0 ? 1u : 0u;
    if (*x != 0u) res -= 0x60;
    return (uint8_t)(res & 0xFF);
}

/* The stage script's object at $FFFA40: X scroll limit +$0A, the right
 * edge +$0C, the mode +$0E, +$10 = $FFFF, +$02 and +$06; then +$1E as a
 * word (`flags_word`) or, when `flags_word` is 0, only its byte cleared. */
static void script_object(uint16_t limit, uint16_t edge, uint16_t mode, uint16_t x, uint16_t y, uint16_t flags_word) {
    sor2_w16(SCRIPT + 0x0Au, limit);
    sor2_w16(SCRIPT + 0x0Cu, edge);
    sor2_w16(SCRIPT + 0x0Eu, mode);
    sor2_w16(SCRIPT + 0x10u, 0xFFFFu);
    sor2_w16(SCRIPT + 0x02u, x);
    sor2_w16(SCRIPT + 0x06u, y);
    if (flags_word != 0u) {
        sor2_w16(SCRIPT + 0x1Eu, flags_word);
    } else {
        sor2_w8(SCRIPT + 0x1Eu, 0u);
    }
}

/* The script object as play leaves it ($006180, $007A4E). */
static void script_object_play(void) { script_object(0x05A0u, 0x009Cu, 0u, 0x0100u, 0x0050u, 0u); }

/* $005DE0-$005E26 (and the stage frame's $007A02-$007A44): one play
 * frame's objects, as sor2_stage_frame.c's play_objects. `r` is what
 * $001A18 left; returns the registers the frame leaves. */
static sor2_left_t play_objects(sor2_left_t r) {
    sor2_floor_push();
    r.d7 = sor2_r16(P1_BUTTONS);
    r = sor2_player_tick(P1, P2, r.d7, r);
    r.d3 = sor2_life_step(P1, r.d3);
    r.d7 = sor2_r16(P2_BUTTONS);
    r = sor2_player_tick(P2, P1, r.d7, r);
    r.d3 = sor2_life_step(P2, r.d3);
    r = sor2_enemy_pass(r);
    r = sor2_enemy_bars(r);
    sor2_item_pass(r.d3);
    r.loose |= SOR2_LOOSE_D2; /* the item handlers' D2 */
    r = sor2_scroll_camera(r);
    r = sor2_scroll_background(r);
    sor2_type6c_timer();
    return r;
}

/* $007986, jumped to: time over, as sor2_stage_frame.c's: the sound
 * $0446, the script object stopped, each player in the game ($82 not
 * negative) at life 0 and knocked down ($007A7A) with the timer stopped,
 * then 121 play frames and the script object back. */
static void time_over(sor2_left_t r) {
    sor2_sound_request(0x0446u);
    script_object(0x0780u, 0x00A0u, 2u, 0x00A0u, 0x0060u, 0x1000u);
    if ((sor2_r16(P1 + OBJ_LIVES) & 0x8000u) == 0u) {
        sor2_w16(P1 + OBJ_LIFE, 0u);
        sor2_time_out_knock(P1);
        sor2_w8(TIMER_STOP, 0xFFu);
    }
    if ((sor2_r16(P2 + OBJ_LIVES) & 0x8000u) == 0u) {
        sor2_w16(P2 + OBJ_LIFE, 0u);
        sor2_time_out_knock(P2);
        sor2_w8(TIMER_STOP, 0xFFu);
    }
    for (unsigned i = 0; i <= 0x78u; i++) {
        r = play_objects(sor2_wait_frames_left(0u, r));
    }
    script_object_play();
}

/* The display off: bit 6 of $FFFDF7 cleared, then $FFFDF6 to the VDP. */
static void display_off(void) {
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* $005EE2-$006058: a VDP DMA to VRAM with the Z80 off the bus (as the
 * stage's set-up, $007C48): mode 2 with DMA on, the length and source
 * registers, $9701, the command's high word and `cmd_lo`, mode 2 back,
 * the command as a long and the source's first word (the cartridge word
 * at `first`) by the CPU. */
static void dma_with_bus(uint32_t len_regs, uint32_t src_regs, uint16_t cmd_lo, uint32_t cmd, uint32_t first) {
    sor2_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUS, 1u) & 0x01u) != 0u) {
    }
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));
    sor2_vdp_ctrl32(len_regs);
    sor2_vdp_ctrl32(src_regs);
    sor2_vdp_ctrl(0x9701u);
    sor2_vdp_ctrl((uint16_t)(cmd >> 16));
    sor2_vdp_ctrl(cmd_lo);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(cmd);
    sor2_vdp_data(sor2_be16(sor2_data(first, 2u)));
    sor2_dev_write(Z80_BUS, 0x0000u, 2u);
}

/*
 * @routine $006214
 *
 * A demo player's face and name, after its caller set the VDP's address
 * ($7E000003 for player 1, $7E800003 for player 2): the 64 face words
 * from the long at $006D22 + kind * 2 to the VDP's data port, then the
 * name's eight bytes from $0073B2 + kind * 4 (on a Japanese console,
 * version bit 7 clear, kind 6's from 8 bytes further) to +$78. `self`
 * is A2. Its callers ($00612A, $006166) read no register it leaves.
 */
void sor2_demo_player_face(uint32_t self) {
    const uint16_t kind2 = (uint16_t)(sor2_r16(self + OBJ_KIND) * 2u);
    uint32_t face = sor2_be32(sor2_data(FACES + (uint32_t)(int32_t)(int16_t)kind2, 4u));
    for (unsigned i = 0; i < 0x40u; i++, face += 2u) sor2_vdp_data(sor2_be16(sor2_data(face, 2u)));
    const uint16_t kind4 = (uint16_t)(kind2 * 2u);
    uint32_t names = NAMES;
    if ((sor2_dev_read(VERSION, 1u) & VERSION_EXPORT) == 0u && kind4 == 0x18u) names += 8u;
    const uint32_t name = names + (uint32_t)(int32_t)(int16_t)kind4;
    sor2_w32(self + OBJ_NAME, sor2_be32(sor2_data(name, 4u)));
    sor2_w32(self + OBJ_NAME + 4u, sor2_be32(sor2_data(name + 4u, 4u)));
}

/* $0060F6-$00616A for one player: +$B0 = $99999900, no continues used,
 * the panel's X +$0A, +$50 = $78, the name's VDP command +$74, the bar
 * tiles +$84, the face's VDP address, the face and name ($006214), then
 * its entry ($007E9C). */
static void player_start(uint32_t self, uint16_t x, uint32_t name_cmd, uint16_t bar, uint32_t face_cmd) {
    sor2_w32(self + 0xB0u, 0x99999900u);
    sor2_w16(self + 0x4Cu, 0u);
    sor2_w16(self + 0x0Au, x);
    sor2_w16(self + 0x50u, 0x78u);
    sor2_w32(self + 0x74u, name_cmd);
    sor2_w16(self + 0x84u, bar);
    sor2_vdp_ctrl32(face_cmd);
    sor2_demo_player_face(self);
    sor2_player_enter(self);
}

/* $0061DE-$006210: a pad's demo playback from the stream the table
 * `streams` names at the demo's offset: its first buttons and frames,
 * and the stream's offset 2. */
static void demo_stream_start(uint32_t streams, uint32_t state) {
    const uint32_t entry = streams + (uint32_t)(int32_t)(int16_t)sor2_r16(DEMO_INDEX);
    const uint32_t stream = sor2_be32(sor2_data(entry, 4u));
    sor2_w8(state, *sor2_data(stream, 1u));
    sor2_w8(state + 1u, *sor2_data(stream + 1u, 1u));
    sor2_w16(state + 2u, 2u);
}

/* $005E74: the demo's set-up, on the mode's first call: as the stage's
 * ($007BD8) to the HUD and the timer, but $FFFD10 left as it is; then
 * the demo's players (player 1's lives 2, player 2's and the stage word
 * $FFFC42 from $0060B6, the characters from $0060D6, both at the demo's
 * offset $FFFD28), the objects $FFF100-$FFFBFF cleared, the enemies
 * reset ($00DD12), the script object, the HUD's colours faded in,
 * $FFFC6A = 4, area 0 and its set-up ($00910C), $FFFC06 = 0, $FFFC16 =
 * 8, the demo on ($FFFD10, $FFFC11 cleared) and both pads' streams. */
static void demo_set_up(uint8_t d3) {
    sor2_wait_frames(0u);
    display_off();
    sor2_w8(0xFFFFFC17u, 0xFFu);
    sor2_w8(0xFFFFFC4Au, 0u);
    sor2_w8(0xFFFFFC4Cu, 0u);
    sor2_w8(0xFFFFFC4Du, 0u);
    sor2_w8(0xFFFFFCFDu, 0u);
    sor2_w8(0xFFFFFCFEu, 0u);
    sor2_w8(0xFFFFFCC9u, 0u);
    sor2_w16(TIMER, 0x9900u);
    sor2_w8(TIMER_STOP, 0u);
    sor2_vdp_init_regs();
    sor2_clear_screen();
    sor2_load_graphics(STAGE_TILES, 0x5C000003u);
    sor2_vdp_ctrl(0x9205u);
    sor2_load_font();
    dma_with_bus(0x940093C0u, 0x96B09554u, 0x0083u, 0x56800003u, 0x0360A8u);
    dma_with_bus(0x940093C0u, 0x96B29524u, 0x0083u, 0x52800003u, 0x036448u);
    dma_with_bus(0x94019310u, 0x96B19514u, 0x0083u, 0x7BE00003u, 0x036228u);
    dma_with_bus(0x940193F0u, 0x96B295E4u, 0x0082u, 0x74000002u, 0x0365C8u);
    sor2_vdp_ctrl32(0x50000003u);
    for (unsigned i = 0; i < 0x140u; i++) sor2_vdp_data(BLANK_TILE);
    (void)sor2_draw_tile_map(HUD_MAP, 0x50A40003u, 3u, 3u);
    sor2_draw_timer();
    const uint32_t index = (uint32_t)(int32_t)(int16_t)sor2_r16(DEMO_INDEX);
    sor2_w16(P1 + OBJ_LIVES, 2u);
    sor2_w16(P2 + OBJ_LIVES, sor2_be16(sor2_data(DEMO_LIVES + index, 2u)));
    sor2_w16(0xFFFFFC42u, sor2_be16(sor2_data(DEMO_LIVES + index + 2u, 2u)));
    sor2_w16(P1 + OBJ_KIND, sor2_be16(sor2_data(DEMO_KINDS + index, 2u)));
    sor2_w16(P2 + OBJ_KIND, sor2_be16(sor2_data(DEMO_KINDS + index + 2u, 2u)));
    player_start(P1, 0x0180u, 0x50880003u, 0x87F0u, 0x7E000003u);
    player_start(P2, 0x01D0u, 0x50B20003u, 0x87F4u, 0x7E800003u);
    for (uint32_t i = 0; i < 0x2C0u; i++) sor2_w32(0xFFFFF100u + 4u * i, 0u);
    sor2_reset_enemies();
    script_object_play();
    sor2_fade_palette(HUD_COLOURS, 0u, 7u, 0x1Fu);
    sor2_w16(0xFFFFFC6Au, 4u);
    sor2_w16(0xFFFFFC44u, 0u);
    sor2_area_setup(d3);
    sor2_w16(0xFFFFFC06u, 0u);
    sor2_w8(0xFFFFFC16u, 8u);
    sor2_w8(DEMO_PLAYING, 0xFFu);
    sor2_w8(0xFFFFFC11u, 0u);
    demo_stream_start(DEMO_STREAMS1, DEMO_STATE1);
    demo_stream_start(DEMO_STREAMS2, DEMO_STATE2);
}

/*
 * @routine $005DB4
 * @inside $005E66
 *
 * The attract demo's frame, mode $08's handler, once a frame from the
 * main loop ($000490). On its first call ($FC02 bit 7 clear, then set)
 * the demo's set-up ($005E74). Else $FFFC2A is counted and a frame
 * waited ($001A18); start on either pad ($FFFC09 or $FFFC0B bit 7) sets
 * the next mode 4 (the title) and clears $FFFD10. Else the play frame's
 * objects and the area flow ($008188); then, while either player plays
 * (state below $36) and the timer runs ($FFFC3E clear), the timer: at 0
 * the time over ($007986, jumped to), else one frame off its two BCD
 * bytes (the step at $005E64, which the RTS at $005E66 ends) and, when
 * the frames byte reaches 0, the timer redrawn ($001CA6, jumped to).
 *
 * `d3` is the D3.B the first player's state handlers and the set-up's
 * area set-up get, as sor2_stage_frame's. Its caller reads no register
 * it leaves.
 */
void sor2_demo_frame(uint8_t d3) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        demo_set_up(d3);
        return;
    }
    sor2_w16(FRAMES, (uint16_t)(sor2_r16(FRAMES) + 1u));
    const sor2_left_t entry = {d3, 0u, 0u, 0u, 0u, 0u};
    sor2_left_t r = sor2_wait_frames_left(0u, entry);
    if ((sor2_r8(P1_PRESSED) & 0x80u) != 0u || (sor2_r8(P2_PRESSED) & 0x80u) != 0u) {
        sor2_w16(SCREEN_MODE, MODE_TITLE);
        sor2_w8(DEMO_PLAYING, 0u);
        return;
    }
    r = play_objects(r);
    sor2_area_flow(r.d3, r.d6, r.d7, r.a6);
    if (sor2_r16(P1 + OBJ_STATE) >= STATE_PLAYING && sor2_r16(P2 + OBJ_STATE) >= STATE_PLAYING) return;
    if (sor2_r8(TIMER_STOP) != 0u) return;
    if (sor2_r16(TIMER) == 0u) {
        time_over(r);
        return;
    }
    const uint8_t *step = sor2_data(TIMER_STEP, 2u);
    unsigned x = 0u;
    sor2_w8(TIMER + 1u, bcd_sub(sor2_r8(TIMER + 1u), step[1], &x));
    sor2_w8(TIMER, bcd_sub(sor2_r8(TIMER), step[0], &x));
    if (sor2_r8(TIMER + 1u) != 0u) return;
    sor2_draw_timer();
}
