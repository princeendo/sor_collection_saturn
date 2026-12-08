/*
 * The stage frame (M2.2b): the main loop's mode handler during play
 * ($00762C, mode $14 of the table at $00118C). On its first call the
 * stage's set-up; then once a frame the players, enemies, items, camera,
 * background and area flow, the stage timer, and the time-over, game-over
 * and continue paths. Port writes go through sor2_vdp_* and
 * sor2_dev_write in the original's order and sizes; the version register
 * and the Z80 bus grant are read through sor2_dev_read. The interrupt
 * masking around the set-up's DMAs (ORI #$0700,SR; MOVE SR,-(A7) ...
 * MOVE (A7)+,SR) is left out.
 *
 * Registers: the play frame's callees leave D3.B, D6.W, D7.W and A6 for
 * the next (sor2_left_t). The players' and enemies' state handlers take
 * D3.B for the hit test (sor2_attack_box writes it to +$28 when the
 * animation frame has no attack box), and the area flow ($008188) takes
 * all four: an area's end keeps D6.W, D7.W and A6 at $FFFC32-$FFFC39
 * ($008812), and passes D3.B to the walk off and the next area's set-up.
 * Each lifted callee returns what it leaves and passes on the rest, but
 * for the values their state handlers leave (and $001A18's object pass
 * leaves in D3): see the callees and the spec.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte: bit 7 set once the stage is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u, /* word: the main loop's next mode */
    MODE_GAME_OVER = 0x0028u,
    CONTINUE = 0xFFFFFC3Fu,    /* byte: the continue screen is up */
    FRAMES = 0xFFFFFC2Au,      /* word: frames played */
    TIMER = 0xFFFFFC3Cu,       /* two BCD bytes: seconds, then frames */
    TIMER_STOP = 0xFFFFFC3Eu,  /* byte: the timer is stopped */
    P1 = 0xFFFFEF00u,
    P2 = 0xFFFFF000u,
    P1_BUTTONS = 0xFFFFFC6Eu,  /* word */
    P2_BUTTONS = 0xFFFFFC70u,  /* word */
    P1_PRESSED = 0xFFFFFC09u,  /* byte: bit 7 start, bit 6 A */
    P2_PRESSED = 0xFFFFFC0Bu,
    OBJ_STATE = 0x00u,         /* word */
    OBJ_ANIM = 0x0Eu,          /* word */
    OBJ_SPEED_Y = 0x2Eu,       /* long */
    OBJ_HOLD = 0x49u,          /* byte */
    OBJ_CONTINUES = 0x4Cu,     /* word */
    OBJ_CREDITS = 0x4Eu,       /* word */
    OBJ_LIFE = 0x80u,          /* word */
    OBJ_LIVES = 0x82u,         /* word: negative, out of the game */
    OBJ_WAIT = 0x92u,          /* word */
    OBJ_OUT = 0xA4u,           /* word: negative, the player is out */
    STATE_OUT = 0x36u,
    STATE_PLAYING = 0x32u,     /* a state below it plays and runs the timer */
    SCRIPT = 0xFFFFFA40u,      /* the stage script's object */
    TALLY = 0xFFFFFC94u,       /* four BCD bytes */
    FONT_BASE = 0xFFFFFC12u,   /* word */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,
    MODE2_DMA = 0x10u,
    VERSION = 0xA10001u,
    VERSION_EXPORT = 0x80u,
    Z80_BUS = 0xA11100u,
    CONTINUE_TEXT = 0x007958u,
    TALLY_STEP = 0x007954u,    /* three BCD bytes added per credit: 100 */
    TIMER_STEP = 0x0076EAu,    /* two BCD bytes subtracted a frame: 0001 */
    PANEL_SPEED = 0x00A572u,   /* long: the players' +$B0 at the start */
    STAGE_TILES = 0x1BBE80u,
    HUD_MAP = 0x00A59Eu,
    HUD_COLOURS = 0x00A5E0u,
    OPTION_FD04 = 0xFFFFFD04u, /* word: an option (4 after a cold reset), copied to $FC6A */
    START_STAGE = 0xFFFFFD0Eu, /* word: the options' first stage */
    BLANK_TILE = 0x0780u,
};

/* The 68000's SBCD and ABCD on one byte: dst -/+ src -/+ *x in BCD; *x
 * becomes the decimal borrow or carry. sor2_bcd_sub is the demo's and
 * the duel's frames' too. */
uint8_t sor2_bcd_sub(uint8_t dst, uint8_t src, unsigned *x) {
    const int lo = (int)(dst & 0x0Fu) - (int)(src & 0x0Fu) - (int)*x;
    int res = (int)(dst & 0xF0u) - (int)(src & 0xF0u) + lo;
    if (lo < 0) res -= 6;
    *x = res < 0 ? 1u : 0u;
    if (*x != 0u) res -= 0x60;
    return (uint8_t)(res & 0xFF);
}

static uint8_t bcd_add(uint8_t dst, uint8_t src, unsigned *x) {
    const unsigned lo = (unsigned)(dst & 0x0Fu) + (src & 0x0Fu) + *x;
    unsigned res = (unsigned)(dst & 0xF0u) + (src & 0xF0u) + lo;
    if (lo > 9u) res += 6u;
    *x = res > 0x99u ? 1u : 0u;
    if (*x != 0u) res += 0x60u;
    return (uint8_t)res;
}

/* The stage script's object at $FFFA40: X scroll limit +$0A, the right
 * edge +$0C, the mode +$0E, +$10 = $FFFF, +$02 and +$06; then +$1E as a
 * word (`flags_word`) or, when `flags_word` is 0, only its byte cleared.
 * The demo's frame's too. */
void sor2_script_object(uint16_t limit, uint16_t edge, uint16_t mode, uint16_t x, uint16_t y, uint16_t flags_word) {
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

/* The script object as play leaves it ($007A4E, $007AEE, $0078AE, $007E3A;
 * the demo's $006180). */
void sor2_script_object_play(void) { sor2_script_object(0x05A0u, 0x009Cu, 0u, 0x0100u, 0x0050u, 0u); }

/* The display off or on: bit 6 of $FFFDF7, then $FFFDF6 to the VDP
 * (the demo's and the duel's set-ups turn it off too). */
void sor2_stage_display(bool on) {
    const uint8_t low = sor2_r8(MODE2_COPY + 1u);
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(on ? low | MODE2_DISPLAY : low & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* One play frame's objects ($007666-$0076A8, $007A02-$007A44; the
 * demo's frame's own copy, $005DE0-$005E26): the
 * floor push ($0076EE); each player's state ($00B4CC, the other player
 * in A1 and its buttons in D7.W) and shown life ($0077D4); the enemies
 * ($00DD8A) and their bars ($001DAE); the items ($010AF0); the camera
 * ($00385C), background ($003162) and the type $6C objects' timer
 * ($007B20). `r` is what $001A18 left; returns the registers the frame
 * leaves (see the file's comment). */
sor2_left_t sor2_play_objects(sor2_left_t r) {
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

/*
 * @routine $007A7A
 *
 * A player still in the game when time runs out: +$49 cleared, +$92 = 3,
 * Y speed +$2E = $FFFAC400, animation $14 (keeping its facing bit),
 * state 6, and the object it holds knocked off ($011BA2, jumped to). Its
 * callers ($0079D2, $0079EA) read only A2 afterwards, which it keeps.
 */
void sor2_time_out_knock(uint32_t self) {
    sor2_w8(self + OBJ_HOLD, 0u);
    sor2_w16(self + OBJ_WAIT, 3u);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFAC400u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x14u));
    sor2_w16(self + OBJ_STATE, 6u);
    sor2_knock_off_linked(self);
}

/* $007986: time over: the sound $0446, the script object stopped, each
 * player in the game ($82 not negative) at life 0 and knocked down
 * ($007A7A) with the timer stopped, then 121 play frames and the script
 * object back. The demo's frame branches here too ($005E46). `r` is what
 * the frame's callees left. */
void sor2_stage_time_over(sor2_left_t r) {
    sor2_sound_request(0x0446u);
    sor2_script_object(0x0780u, 0x00A0u, 2u, 0x00A0u, 0x0060u, 0x1000u);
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
        r = sor2_play_objects(sor2_wait_frames_left(0u, r));
    }
    sor2_script_object_play();
}

/* $007AA4: both players out: the continue screen flag, the sound $0119,
 * the script object stopped, 300 frames ($001A18 with $012B), the script
 * object back and the next mode $28. */
static void game_over(void) {
    sor2_w8(CONTINUE, 0xFFu);
    sor2_sound_request(0x0119u);
    sor2_script_object(0x0780u, 0x00A0u, 4u, 0x00A0u, 0x0060u, 0x1000u);
    sor2_wait_frames(0x012Bu);
    sor2_script_object_play();
    sor2_w16(SCREEN_MODE, MODE_GAME_OVER);
}

/* $0078E6-$00790A: the tally $FFFC94 (cleared first) plus 100 (BCD, the
 * three bytes at $007954) `count` times: a DBF from `count` - 1, none
 * when that is negative as a word. */
static void tally(uint16_t count) {
    sor2_w32(TALLY, 0u);
    const uint16_t last = (uint16_t)(count - 1u);
    if ((last & 0x8000u) != 0u) return;
    const uint8_t *step = sor2_data(TALLY_STEP, 3u);
    for (uint32_t n = 0; n <= last; n++) {
        unsigned x = 0u;
        for (int i = 2; i >= 0; i--) {
            sor2_w8(TALLY + (uint32_t)i, bcd_add(sor2_r8(TALLY + (uint32_t)i), step[i], &x));
        }
    }
}

/* $0078E6: a player's continues (+$4C) and credits (+$4E) as six-digit
 * hundreds at `cmd_a` and `cmd_b` ($008F2C), with the tile $2F (plus the
 * tile base) after the first. */
static void continue_counts(uint32_t self, uint32_t cmd_a, uint32_t cmd_b) {
    tally(sor2_r16(self + OBJ_CONTINUES));
    sor2_draw_bcd6_at(TALLY, cmd_a);
    sor2_vdp_data((uint16_t)(0x2Fu + sor2_r16(FONT_BASE)));
    tally(sor2_r16(self + OBJ_CREDITS));
    sor2_draw_bcd6_at(TALLY, cmd_b);
}

/* $007802: the continue screen's frame: the script object stopped, a
 * frame; on a Japanese console a player in the game pressing A shows its
 * counts ($0078E6); unless a player presses start, nothing more. Start:
 * the text at $007958 blanks the line, the script object back, the flag
 * $FFFC3F cleared and the sound 2. */
static void continue_frame(void) {
    sor2_script_object(0x0780u, 0x00A0u, 0u, 0x00A0u, 0x0060u, 0x1000u);
    sor2_wait_frames(0u);
    if ((sor2_r16(P1 + OBJ_LIVES) & 0x8000u) == 0u && (sor2_dev_read(VERSION, 1u) & VERSION_EXPORT) == 0u &&
        (sor2_r8(P1_PRESSED) & 0x40u) != 0u) {
        continue_counts(P1, 0x50060003u, 0x50140003u);
    }
    if ((sor2_r8(P1_PRESSED) & 0x80u) == 0u) {
        if ((sor2_r16(P2 + OBJ_LIVES) & 0x8000u) == 0u && (sor2_dev_read(VERSION, 1u) & VERSION_EXPORT) == 0u &&
            (sor2_r8(P2_PRESSED) & 0x40u) != 0u) {
            continue_counts(P2, 0x50300003u, 0x503E0003u);
        }
        if ((sor2_r8(P2_PRESSED) & 0x80u) == 0u) return;
    }
    sor2_draw_text_at(CONTINUE_TEXT);
    sor2_script_object_play();
    sor2_w8(CONTINUE, 0u);
    sor2_sound_request(2u);
}

/* $007C48-$007DBE: a VDP DMA to VRAM with the Z80 off the bus: mode 2
 * with DMA on, the length and source registers, $9701, the command's
 * high word and `cmd_lo`, mode 2 back, the command as a long and the
 * source's first word (the cartridge word at `first`) by the CPU. The
 * demo's ($005EE2-$006058) and the duel's ($0106C4-$01083A) set-ups'
 * copies too. */
void sor2_stage_dma_with_bus(uint32_t len_regs, uint32_t src_regs, uint16_t cmd_lo, uint32_t cmd, uint32_t first) {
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

/* $007E9C's caller's part for one player: +$B0 from $00A572, no
 * continues used, the panel's X, then its entry ($007E9C). */
static void player_start(uint32_t self, uint16_t x) {
    sor2_w32(self + 0xB0u, sor2_be32(sor2_data(PANEL_SPEED, 4u)));
    sor2_w16(self + OBJ_CONTINUES, 0u);
    sor2_w16(self + 0x0Au, x);
    sor2_player_enter(self);
}

/* $007BD8: the stage's set-up, on the mode's first call. */
static void stage_set_up(uint8_t d3) {
    sor2_w8(0xFFFFFD10u, 0u);
    sor2_wait_frames(0u);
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
    player_start(P1, 0x0180u);
    player_start(P2, 0x01D0u);
    for (uint32_t i = 0; i < 0x2C0u; i++) sor2_w32(0xFFFFF100u + 4u * i, 0u);
    sor2_reset_enemies();
    sor2_script_object_play();
    sor2_fade_palette(HUD_COLOURS, 0u, 7u, 0x1Fu);
    sor2_w16(0xFFFFFC6Au, sor2_r16(OPTION_FD04));
    sor2_w16(0xFFFFFC42u, (uint16_t)(sor2_r16(START_STAGE) * 2u));
    sor2_w16(0xFFFFFC44u, 0u);
    sor2_area_setup(d3);
    sor2_w16(0xFFFFFC06u, 0u);
    sor2_w8(0xFFFFFC16u, 8u);
}

/*
 * @routine $00762C
 *
 * The stage frame, mode $14's handler, once a frame from the main loop
 * ($000490). On its first call ($FC02 bit 7 clear, then set) the stage's
 * set-up ($007BD8). While $FFFC3F is set, the continue screen's frame
 * ($007802). Else $FFFC2A is counted; when player 1 is out (+$A4
 * negative) and player 2 is out too (state $36 or +$A4 negative), the game
 * over ($007AA4). Else a frame ($001A18), the play frame's objects and
 * the area flow ($008188); then, while either player plays (state below
 * $32) and the timer runs ($FFFC3E clear), the timer: at 0 the time over
 * ($007986), else one frame off its two BCD bytes and, when the frames
 * byte reaches 0, the timer redrawn ($001CA6, which the original jumps
 * to).
 *
 * `d3` is the D3.B the first player's state handlers get: on the 68000,
 * what $001A18's object pass leaves (no lift returns it). The area flow
 * gets the D3.B, D6.W, D7.W and A6 the callees before $0076AC leave (the
 * file's comment): D6.W and D7.W from player 2's move ($00D6C8), the
 * enemies' last area move ($00EDDC), the bars' take down ($001E24) or
 * the camera's and background's drawing ($003BE0, $003CCA); A6 from
 * $001A18, the bars' put up ($001E2E) or the drawing. The D6.W $001A18
 * leaves is overwritten by both players' moves, its D7.W by the buttons
 * loads. Its caller reads no register it leaves.
 */
void sor2_stage_frame(uint8_t d3) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        stage_set_up(d3);
        return;
    }
    if (sor2_r8(CONTINUE) != 0u) {
        continue_frame();
        return;
    }
    sor2_w16(FRAMES, (uint16_t)(sor2_r16(FRAMES) + 1u));
    if ((sor2_r16(P1 + OBJ_OUT) & 0x8000u) != 0u &&
        (sor2_r16(P2 + OBJ_STATE) == STATE_OUT || (sor2_r16(P2 + OBJ_OUT) & 0x8000u) != 0u)) {
        game_over();
        return;
    }
    const sor2_left_t entry = {d3, 0u, 0u, 0u, 0u, 0u};
    const sor2_left_t r = sor2_play_objects(sor2_wait_frames_left(0u, entry)); /* $007660 */
    sor2_area_flow(r.d3, r.d6, r.d7, r.a6);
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
