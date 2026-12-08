/*
 * The duel's frame (M2.2c): the main loop's mode handler in the duel
 * ($01010E, mode $20 of the table at $00118C). On its first call the
 * duel's set-up; then once a frame the two players and their bars, the
 * round's end (a player down with no health shown, or the time out), the
 * objects, camera and background, and the timer. Port writes go through
 * sor2_vdp_* and sor2_dev_write in the original's order and sizes; the
 * Z80 bus grant is read through sor2_dev_read. The interrupt masking
 * around the set-up's DMAs (ORI #$0700,SR; MOVE SR,-(A7) ... MOVE
 * (A7)+,SR) is left out.
 *
 * Registers, as in the stage frame (sor2_stage_frame.c): the frame's
 * callees leave D3.B, D6.W, D7.W and A6 for the next (sor2_left_t), and
 * each lifted callee returns what it leaves. A player's bar ($0104B4)
 * leaves D3.B = $DA while the player's state is below $36. Not modelled:
 * what the state handlers leave in D3 (sor2_player_tick passes its D3
 * on), and after a round's end the D3.B the next set-up ($00910C) gets
 * and the D7.W the fade ($008812) keeps: on the 68000 what the letters'
 * unpacking ($0030C0 saves D0-D2 and A2 only), the frame waits, the
 * entries ($007E9C) and the enemies' reset leave; here the D3.B and D7.W
 * the frame's callees left. The fade keeps D6.W and A6 from the last
 * $001A18 (sor2_wait_frames_left) at $FFFC32-$FFFC39, which nothing reads
 * before $001824 or $001884 writes them again.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte: bit 7 set once the duel is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u, /* word: the main loop's next mode */
    MODE_SELECT = 0x0018u,
    ROUND_OVER = 0xFFFFFC3Fu,  /* byte: set by the winner's letters, until start */
    FRAMES = 0xFFFFFC2Au,      /* word: frames played */
    TIMER = 0xFFFFFC3Cu,       /* two BCD bytes: seconds, then frames */
    TIMER_STOP = 0xFFFFFC3Eu,  /* byte: the timer is stopped */
    TIMER_STEP = 0x0101F6u,    /* two BCD bytes subtracted a frame: 0003 */
    NO_JUMP = 0xFFFFFD14u,     /* byte: set, the buttons lose A and B ($BFBF) */
    P1 = 0xFFFFEF00u,
    P2 = 0xFFFFF000u,
    P1_BUTTONS = 0xFFFFFC6Eu,  /* word */
    P2_BUTTONS = 0xFFFFFC70u,  /* word */
    P1_PRESSED = 0xFFFFFC09u,  /* byte: bit 7 start */
    P2_PRESSED = 0xFFFFFC0Bu,
    LETTERS = 0xFFFFFCA0u,     /* long: the winner's letters' table */
    OBJ_STATE = 0x00u,         /* word */
    OBJ_KIND = 0x0Cu,          /* word: the character */
    OBJ_TIMER = 0x50u,         /* word */
    OBJ_WINS = 0x56u,          /* word: rounds won */
    OBJ_LIFE = 0x80u,          /* word */
    OBJ_LIVES = 0x82u,         /* word */
    OBJ_SHOWN = 0xA8u,         /* word: the life the bar shows */
    STATE_DOWN = 8u,
    STATE_BAR = 0x36u,         /* a state below it has its bar drawn */
    STATE_PLAYING = 0x32u,     /* a state below it runs the timer */
    WINS_NEEDED = 2u,
    SCRIPT = 0xFFFFFA40u,      /* the stage script's object */
    MODE2_COPY = 0xFFFFFDF6u,  /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,
    MODE2_DMA = 0x10u,
    Z80_BUS = 0xA11100u,
    STAGE_TILES = 0x1BBE80u,
    HUD_MAP = 0x00A59Eu,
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

/* The display off: bit 6 of $FFFDF7 cleared, then $FFFDF6 to the VDP. */
static void display_off(void) {
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(sor2_r8(MODE2_COPY + 1u) & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* $0106C4-$01083A: a VDP DMA to VRAM with the Z80 off the bus (as the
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

/* A player's start in the duel: +$B0 = $99999900, the panel's X +$0A,
 * no rounds won, two lives, its entry ($007E9C) and +$50 = $1E. */
static void player_start(uint32_t self, uint16_t x) {
    sor2_w32(self + 0xB0u, 0x99999900u);
    sor2_w16(self + 0x0Au, x);
    sor2_w16(self + OBJ_WINS, 0u);
    sor2_w16(self + OBJ_LIVES, 2u);
    sor2_player_enter(self);
    sor2_w16(self + OBJ_TIMER, 0x1Eu);
}

/* $010654: the duel's set-up, on the mode's first call: as the stage's
 * ($007BD8) to the HUD and the timer; then the players (player 2's
 * panel at $21D0 when both play the same character), the objects
 * $FFF100-$FFFBFF cleared, the enemies reset ($00DD12), $FFFC6A from
 * $FFFD04, stage $10 and the area from $FFFD12, the area's set-up
 * ($00910C), $FFFC06 = 0 and $FFFC16 = 8. */
static void duel_set_up(uint8_t d3) {
    sor2_w8(0xFFFFFD10u, 0u);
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
    player_start(P1, 0x0180u);
    player_start(P2, 0x01D0u);
    if (sor2_r16(P2 + OBJ_KIND) == sor2_r16(P1 + OBJ_KIND)) sor2_w16(P2 + 0x0Au, 0x21D0u);
    for (uint32_t i = 0; i < 0x2C0u; i++) sor2_w32(0xFFFFF100u + 4u * i, 0u);
    sor2_reset_enemies();
    sor2_w16(0xFFFFFC6Au, sor2_r16(0xFFFFFD04u));
    sor2_w16(0xFFFFFC42u, 0x0010u);
    sor2_w16(0xFFFFFC44u, sor2_r16(0xFFFFFD12u));
    sor2_area_setup(d3);
    sor2_w16(0xFFFFFC06u, 0u);
    sor2_w8(0xFFFFFC16u, 8u);
}

/* $0104E6: after a round, until a player presses start: the script
 * object stopped ($FFFA40: +$0A = $0780, +$0C = $A0, +$0E = 0, +$10 =
 * $FFFF, +$02 = $A0, +$06 = $60, +$1E = $1000) and a frame; start (bit 7
 * of $FFFC09 or $FFFC0B) puts it back (+$0A = $05A0, +$0E = 0, +$10 =
 * $FFFF, the byte +$1E = 0), clears $FFFC3F and requests the sound 2. */
static void wait_for_start(void) {
    sor2_w16(SCRIPT + 0x0Au, 0x0780u);
    sor2_w16(SCRIPT + 0x0Cu, 0x00A0u);
    sor2_w16(SCRIPT + 0x0Eu, 0u);
    sor2_w16(SCRIPT + 0x10u, 0xFFFFu);
    sor2_w16(SCRIPT + 0x02u, 0x00A0u);
    sor2_w16(SCRIPT + 0x06u, 0x0060u);
    sor2_w16(SCRIPT + 0x1Eu, 0x1000u);
    sor2_wait_frames(0u);
    if ((sor2_r8(P1_PRESSED) & 0x80u) == 0u && (sor2_r8(P2_PRESSED) & 0x80u) == 0u) return;
    sor2_w16(SCRIPT + 0x0Au, 0x05A0u);
    sor2_w16(SCRIPT + 0x0Eu, 0u);
    sor2_w16(SCRIPT + 0x10u, 0xFFFFu);
    sor2_w8(SCRIPT + 0x1Eu, 0u);
    sor2_w8(ROUND_OVER, 0u);
    sor2_sound_request(2u);
}

/* $010582: after the winner's letters: the marks ($0105DE) and 120
 * frames; at two wins the next mode is the select ($FFFC00 = $18) and
 * the screen fades out ($008812, which the original jumps to). Else the
 * screen fades out, the timer is $9900 again and drawn ($001CA6), both
 * players enter again ($007E9C), the enemies are reset ($00DD12),
 * $FFFC4A and $FFFC4C cleared and the area set up again ($00910C, jumped
 * to). `r` is what the frame's callees left; the fade keeps D6.W, D7.W
 * and A6 from $001A18 (see the file's comment). */
static void round_end(sor2_left_t r) {
    sor2_duel_marks();
    r = sor2_wait_frames_left(0x77u, r);
    if (sor2_r16(P1 + OBJ_WINS) == WINS_NEEDED || sor2_r16(P2 + OBJ_WINS) == WINS_NEEDED) {
        sor2_w16(SCREEN_MODE, MODE_SELECT);
        sor2_screen_fade_out(r.d6, r.d7, r.a6);
        return;
    }
    sor2_screen_fade_out(r.d6, r.d7, r.a6);
    sor2_w16(TIMER, 0x9900u);
    sor2_draw_timer();
    sor2_player_enter(P1);
    sor2_player_enter(P2);
    sor2_reset_enemies();
    sor2_w8(0xFFFFFC4Au, 0u);
    sor2_w8(0xFFFFFC4Cu, 0u);
    sor2_area_setup(r.d3);
}

/* $0102A2, $0102B6, $010576: a round won (the winner's +$56 counted, its
 * letters' table at $FFFCA0) or drawn (`winner` 0), then the letters
 * ($0102CA) and the round's end. */
static void round_won(uint32_t winner, uint32_t letters, sor2_left_t r) {
    if (winner != 0u) sor2_w16(winner + OBJ_WINS, (uint16_t)(sor2_r16(winner + OBJ_WINS) + 1u));
    sor2_w32(LETTERS, letters);
    sor2_duel_win_letters();
    round_end(r);
}

/*
 * @routine $0102A2
 *
 * Player 2 wins the round: its rounds won +$56 counted, its letters'
 * table $010418 at $FFFCA0, the letters ($0102CA) and the round's end
 * ($010582). The duel's frame branches here (Bcc.W at $01017A and
 * $01017E: player 1 down with no health shown; $01056E: the time out
 * with player 1's health below player 2's). `r` is what the frame's
 * callees left (see the file's comment). It returns to the frame's
 * caller, which reads no register it leaves.
 */
void sor2_duel_p2_wins_round(sor2_left_t r) {
    round_won(P2, 0x010418u, r);
}

/* $010556: time out: the sound $0446; the player with more health wins
 * (a signed compare), else a draw. */
static void time_out(sor2_left_t r) {
    sor2_sound_request(0x0446u);
    const int16_t p1 = (int16_t)sor2_r16(P1 + OBJ_LIFE);
    const int16_t p2 = (int16_t)sor2_r16(P2 + OBJ_LIFE);
    if (p1 == p2) {
        round_won(0u, 0x010466u, r);
    } else if (p1 < p2) {
        sor2_duel_p2_wins_round(r);
    } else {
        round_won(P1, 0x0103CAu, r);
    }
}

/* $0104B4 (sor2_duel_bar) and the D3.B it leaves: $DA ($87D187DA's low
 * byte, which $001D3E keeps) for a state below $36, else `d3`. */
static uint8_t duel_bar(uint32_t self, uint8_t d3) {
    const bool below = sor2_r16(self + OBJ_STATE) < STATE_BAR;
    sor2_duel_bar(self);
    return below ? 0xDAu : d3;
}

/* The buttons word at `at`, without A and B ($BFBF) while $FFFD14 is set. */
static uint16_t buttons(uint32_t at) {
    uint16_t b = sor2_r16(at);
    if (sor2_r8(NO_JUMP) != 0u) b &= 0xBFBFu;
    return b;
}

/* A player down (state 8) with no health shown (+$A8 0 or negative). */
static bool down_out(uint32_t self) {
    return sor2_r16(self + OBJ_STATE) == STATE_DOWN && (int16_t)sor2_r16(self + OBJ_SHOWN) <= 0;
}

/*
 * @routine $01010E
 *
 * The duel's frame, mode $20's handler, once a frame from the main loop
 * ($000490). On its first call ($FC02 bit 7 clear, then set) the set-up
 * ($010654). While $FFFC3F is set, the wait for start ($0104E6). Else
 * $FFFC2A is counted, a frame ($001A18), the walls ($0101FA), player 1's
 * state ($00B4CC with player 2 as the other and $FFFC6E) and bar
 * ($0104B4), player 2's ($FFFC70); the buttons lose A and B while
 * $FFFD14 is set. Player 1 down with no health shown: player 2 wins the
 * round ($0102A2); player 2 so: player 1 wins ($0102B6). Else the enemy
 * pass ($00DD8A), the bars ($001DAE), the items ($010AF0), the camera
 * ($00385C), the background ($003162) and the type $6C objects' timer
 * ($007B20); then, while either player plays (state below $32) and the
 * timer runs ($FFFC3E clear), the timer: at 0 the time out ($010556),
 * else three frames off its two BCD bytes and, when the frames byte
 * reaches 0, the timer redrawn ($001CA6, which the original jumps to).
 *
 * `d3` is the D3.B the frame starts with (what the main loop's last pass
 * left; the main loop gives 0, as to the stage frame). Its caller reads
 * no register it leaves.
 */
void sor2_duel_frame(uint8_t d3) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        duel_set_up(d3);
        return;
    }
    if (sor2_r8(ROUND_OVER) != 0u) {
        wait_for_start();
        return;
    }
    sor2_w16(FRAMES, (uint16_t)(sor2_r16(FRAMES) + 1u));
    sor2_left_t r = sor2_wait_frames_left(0u, (sor2_left_t){d3, 0u, 0u, 0u, 0u, 0u});
    sor2_duel_walls();
    r.d7 = buttons(P1_BUTTONS);
    r = sor2_player_tick(P1, P2, r.d7, r);
    r.d3 = duel_bar(P1, r.d3);
    r.d7 = buttons(P2_BUTTONS);
    r = sor2_player_tick(P2, P1, r.d7, r);
    r.d3 = duel_bar(P2, r.d3);
    if (down_out(P1)) {
        sor2_duel_p2_wins_round(r);
        return;
    }
    if (down_out(P2)) {
        round_won(P1, 0x0103CAu, r);
        return;
    }
    r = sor2_enemy_pass(r);
    r = sor2_enemy_bars(r);
    sor2_item_pass(r.d3);
    r.loose |= SOR2_LOOSE_D2; /* the item handlers' D2 */
    r = sor2_scroll_camera(r);
    r = sor2_scroll_background(r);
    sor2_type6c_timer();
    if (sor2_r16(P1 + OBJ_STATE) >= STATE_PLAYING && sor2_r16(P2 + OBJ_STATE) >= STATE_PLAYING) return;
    if (sor2_r8(TIMER_STOP) != 0u) return;
    if (sor2_r16(TIMER) == 0u) {
        time_out(r);
        return;
    }
    const uint8_t *step = sor2_data(TIMER_STEP, 2u);
    unsigned x = 0u;
    sor2_w8(TIMER + 1u, bcd_sub(sor2_r8(TIMER + 1u), step[1], &x));
    sor2_w8(TIMER, bcd_sub(sor2_r8(TIMER), step[0], &x));
    if (sor2_r8(TIMER + 1u) != 0u) return;
    sor2_draw_timer();
}
