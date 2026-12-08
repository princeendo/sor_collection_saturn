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
 * The frame's time over branches into the stage frame's ($007986,
 * sor2_stage_time_over). The play frame's objects ($005DE0-$005E26), the
 * BCD step, the script object, the display and the set-up's DMAs
 * ($005EE2-$006058) are copies in the ROM of the stage frame's code; the
 * stage frame's C (sor2_play_objects, sor2_bcd_sub, sor2_script_object,
 * sor2_stage_display, sor2_stage_dma_with_bus) runs them for both.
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
    P1_PRESSED = 0xFFFFFC09u,  /* byte: bit 7 start */
    P2_PRESSED = 0xFFFFFC0Bu,
    OBJ_STATE = 0x00u,         /* word */
    OBJ_KIND = 0x0Cu,          /* word: the character */
    OBJ_LIVES = 0x82u,         /* word: negative, out of the game */
    OBJ_NAME = 0x78u,          /* eight bytes */
    STATE_PLAYING = 0x36u,     /* a state below it runs the timer */
    VERSION = 0xA10001u,
    VERSION_EXPORT = 0x80u,
    STAGE_TILES = 0x1BBE80u,
    HUD_MAP = 0x00A59Eu,
    HUD_COLOURS = 0x00A5E0u,
    FACES = 0x006D22u,         /* longs: a character's 64-word face tiles */
    NAMES = 0x0073B2u,         /* eight bytes a character; Japan's fourth at + $20 */
    BLANK_TILE = 0x0780u,
};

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
 * 8, the demo on ($FFFD10, $FFFC11 cleared) and both pads' streams.
 * D2 reaches the area set-up ($00910C, whose handlers for some areas fill
 * $FF9800 with it) as the mode's first frame wait leaves it from 0: on the
 * 68000 it is what the previous mode left (0 after the reset's register
 * load at $00028C; a stage, demo or duel played before leaves its own),
 * which the main loop does not carry (as D3); the code from here to
 * $00910C writes no D2 long ($0030C0, $001BB8 and $00F6D0 restore it). */
static void demo_set_up(uint8_t d3) {
    const uint32_t d2 = sor2_wait_frames_left(0u, (sor2_left_t){0u, 0u, 0u, 0u, 0u, 0u}).d2;
    sor2_stage_display(false);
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
    sor2_stage_dma_with_bus(0x940093C0u, 0x96B09554u, 0x0083u, 0x56800003u, 0x0360A8u);
    sor2_stage_dma_with_bus(0x940093C0u, 0x96B29524u, 0x0083u, 0x52800003u, 0x036448u);
    sor2_stage_dma_with_bus(0x94019310u, 0x96B19514u, 0x0083u, 0x7BE00003u, 0x036228u);
    sor2_stage_dma_with_bus(0x940193F0u, 0x96B295E4u, 0x0082u, 0x74000002u, 0x0365C8u);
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
    sor2_script_object_play();
    sor2_fade_palette(HUD_COLOURS, 0u, 7u, 0x1Fu);
    sor2_w16(0xFFFFFC6Au, 4u);
    sor2_w16(0xFFFFFC44u, 0u);
    sor2_area_setup(d3, d2);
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
    r = sor2_play_objects(r);
    sor2_area_flow(r.d3, r.d6, r.d7, r.a6, r.d2);
    if (sor2_r16(P1 + OBJ_STATE) >= STATE_PLAYING && sor2_r16(P2 + OBJ_STATE) >= STATE_PLAYING) return;
    if (sor2_r8(TIMER_STOP) != 0u) return;
    if (sor2_r16(TIMER) == 0u) {
        sor2_stage_time_over(r);
        return;
    }
    const uint8_t *step = sor2_data(TIMER_STEP, 2u);
    unsigned x = 0u;
    sor2_w8(TIMER + 1u, sor2_bcd_sub(sor2_r8(TIMER + 1u), step[1], &x));
    sor2_w8(TIMER, sor2_bcd_sub(sor2_r8(TIMER), step[0], &x));
    if (sor2_r8(TIMER + 1u) != 0u) return;
    sor2_draw_timer();
}
