/*
 * The character select screen's mode handler and its redraw (M2.2b): the
 * players' select records at $FFEF00 and $FFF000 (+$0C the character, 0-6
 * in twos; +$3A set once chosen), the name, picture and stat bars of each
 * character, the four portraits and the set-up of the screen. Drawing goes
 * through the VDP ports in the original's order and sizes; the version
 * register and the Z80 bus grant are read through sor2_dev_read.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    P1 = 0xFFFFEF00u, /* the select records */
    P2 = 0xFFFFF000u,
    REC_KIND = 0x0Cu,    /* word: the character, 0-6 in twos */
    REC_CHOSEN = 0x3Au,  /* byte: nonzero once chosen */
    REC_NAME = 0x74u,    /* long: the name's VDP command, then eight letters */
    REC_FLAGS = 0x1Eu,   /* byte */
    P1_PRESSED = 0xFFFFFC09u,
    P2_PRESSED = 0xFFFFFC0Bu,
    MODE_FLAGS = 0xFFFFFC02u,    /* byte: bit 7 set once the screen is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u,   /* word: the main loop's mode */
    MODE_STAGE = 0x0014u,
    MODE_DUEL = 0x0020u,         /* a duel's mode after the select screen */
    FLAGS = 0xFFFFFC11u,         /* byte: bit 3 set while the screen is up */
    FLAG_SHOWN = 0x08u,
    GAME_MODE = 0xFFFFFC18u,     /* word: 0 one player, 1 two, 2 duel */
    CHOSE = 0xFFFFFC50u,         /* four bytes, one a character */
    MODE2_COPY = 0xFFFFFDF6u,    /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,       /* its low byte's display bit */
    MODE2_DMA = 0x10u,           /* its low byte's DMA bit */
    VERSION = 0xA10001u,
    VERSION_EXPORT = 0x80u,
    Z80_BUS = 0xA11100u,
    NAMES = 0x0073B2u,           /* eight letters a character; Sammy's 8 on */
    PICTURES = 0x0073DAu,        /* a character's picture map from + kind * 2 */
    STAT_GLYPHS_P1 = 0x007580u,
    STAT_GLYPHS_P2 = 0x00758Cu,
    FACES = 0x006D22u,           /* a character's face tiles from + kind * 2 */
    PICTURE_ATTR = 0x0500u,
    PORTRAIT_ATTR = 0x2300u,
    PORTRAIT_TAKEN_ATTR = 0x4300u,
    FADE_COLOURS = 0x00A5E0u,
    SOUND_DONE = 0x0001u,
    SOUND_MUSIC = 0x0118u,
    SOUND_MOVE = 0x0437u,        /* a duel option changed */
    SOUND_PICK = 0x0438u,        /* a duel option taken */
    FONT_BASE = 0xFFFFFC12u,     /* word: the text's tile base */
    DUEL_STAGE = 0xFFFFFD12u,    /* word: the duel's stage, 0-14 in twos */
    DUEL_NO_JUMP = 0xFFFFFD14u,  /* byte: the duel's no-jump option */
    DUEL_STAGE_TEXT = 0x0075B8u, /* $001AF2 records */
    DUEL_JUMP_TEXT = 0x0075C4u,
    DUEL_NO_JUMP_TEXT = 0x0075D4u,
    PRESS_LEFT = 0x04u,          /* $FC09's bits */
    PRESS_RIGHT = 0x08u,
    PRESS_SIDE = 0x0Cu,
    PRESS_TAKE = 0xA0u,          /* start or A */
};

/* The portraits' maps and VDP commands ($007294-$007330, $007004-$007066). */
static const uint32_t PORTRAIT_MAP[4] = {0x034998u, 0x0349D8u, 0x034A18u, 0x034A58u};
static const uint32_t PORTRAIT_CMD[4] = {0x62880003u, 0x62980003u, 0x62A80003u, 0x62B80003u};

static bool export_console(void) { return (sor2_dev_read(VERSION, 1u) & VERSION_EXPORT) != 0u; }

/* $00712A, $00715A: the record's name for the character `kind`: its VDP
 * command, then eight letters; a Japanese console names Skate Sammy. */
static void put_name(uint32_t rec, uint32_t cmd) {
    sor2_w32(rec + REC_NAME, cmd);
    const uint16_t off = (uint16_t)(sor2_r16(rec + REC_KIND) << 2);
    uint32_t names = NAMES;
    if (!export_console() && off == 0x0018u) names += 8u;
    const uint8_t *name = sor2_data(names + (uint32_t)(int32_t)(int16_t)off, 8u);
    sor2_w32(rec + REC_NAME + 4u, sor2_be32(name));
    sor2_w32(rec + REC_NAME + 8u, sor2_be32(name + 4u));
}

/* $007186, $007248: the character's picture (a Japanese console's Skate
 * has its own) and its stat bars. */
static void put_picture(uint32_t rec, uint32_t cmd, uint32_t glyphs, uint32_t bars_cmd) {
    const uint16_t off = (uint16_t)(sor2_r16(rec + REC_KIND) << 1);
    uint32_t map = sor2_be32(sor2_data(PICTURES + (uint32_t)(int32_t)(int16_t)off, 4u));
    if (!export_console() && off == 0x000Cu) map += 0x14u;
    (void)sor2_draw_byte_map(map, cmd, 9u, 1u, PICTURE_ATTR);
    sor2_draw_stat_bars(sor2_r16(rec + REC_KIND), glyphs, bars_cmd);
}

/* $0071CE, $007212: the record's cursor object at `obj`. */
static void put_cursor(uint32_t obj, uint32_t rec, uint16_t anim, uint16_t x0) {
    sor2_w16(obj + 0x0Au, 0x0580u);
    sor2_w16(obj + 0x0Cu, anim);
    sor2_w16(obj + 0x10u, 0xFFFFu);
    sor2_w16(obj + 0x0Eu, 0x0000u);
    sor2_w8(obj + 0x1Eu, 0x10u);
    sor2_w16(obj + 0x02u, (uint16_t)((uint16_t)(sor2_r16(rec + REC_KIND) << 5) + x0));
    sor2_w16(obj + 0x06u, 0x005Cu);
}

/*
 * @routine $007126
 *
 * Redraw the select screen: both records' names (+$74: the VDP command,
 * then the eight letters), player 1's picture and stat bars and cursor
 * object ($FFFA00); in a game for two ($FC18 nonzero) also player 2's
 * ($F01E bit 4 set, the cursor at $FFFA20). Then the characters taken
 * ($FFFC50, $007334) and the four portraits, a taken one in palette 2.
 * Its callers ($006B2C, $0070C0; $0069FE and $006A08 jump to it, so it
 * returns to the main loop) read no register it leaves.
 */
void sor2_select_draw(void) {
    put_name(P1, 0x69160003u);
    put_name(P2, 0x692E0003u);
    put_picture(P1, 0x67840003u, STAT_GLYPHS_P1, 0x68980003u);
    put_cursor(0xFFFFFA00u, P1, 0x0098u, 0x0026u);
    if (sor2_r16(GAME_MODE) != 0u) {
        sor2_w8(P2 + REC_FLAGS, (uint8_t)(sor2_r8(P2 + REC_FLAGS) | 0x10u));
        put_cursor(0xFFFFFA20u, P2, 0x009Au, 0x0046u);
        put_picture(P2, 0x67BA0003u, STAT_GLYPHS_P2, 0x68B40003u);
    }
    sor2_w32(CHOSE, 0u);
    sor2_select_mark(P1);
    if (sor2_r16(GAME_MODE) != 0u) sor2_select_mark(P2);
    for (unsigned i = 0; i < 4u; i++) {
        const uint16_t attr = sor2_r8(CHOSE + i) != 0u ? PORTRAIT_TAKEN_ATTR : PORTRAIT_ATTR;
        (void)sor2_draw_byte_map(PORTRAIT_MAP[i], PORTRAIT_CMD[i], 7u, 7u, attr);
    }
}

/* The display off or on: bit 6 of $FFFDF7, then $FFFDF6 to the VDP. */
static void display(bool on) {
    const uint8_t low = sor2_r8(MODE2_COPY + 1u);
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(on ? low | MODE2_DISPLAY : low & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* A VDP DMA to VRAM with the Z80 off the bus ($006EA2, $006F0C, $006F6A):
 * mode 2 with DMA on, the length and source registers, the command's two
 * words, mode 2 back, the command as a long, and the source's first word
 * again by the CPU. */
static void dma_to_vram(uint32_t len_regs, uint32_t src_regs, uint16_t src_high, uint32_t cmd, uint32_t long_cmd,
                        uint32_t src) {
    sor2_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor2_dev_read(Z80_BUS, 1u) & 0x01u) != 0u) {
    }
    sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));
    sor2_vdp_ctrl32(len_regs);
    sor2_vdp_ctrl32(src_regs);
    sor2_vdp_ctrl(src_high);
    sor2_vdp_ctrl((uint16_t)(cmd >> 16));
    sor2_vdp_ctrl((uint16_t)cmd);
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
    sor2_vdp_ctrl32(long_cmd);
    sor2_vdp_data(sor2_be16(sor2_data(src, 2u)));
    sor2_dev_write(Z80_BUS, 0x0000u, 2u);
}

/* $006E14-$006E66: a select record's start. */
static void record_start(uint32_t rec, uint16_t player, uint16_t x, uint8_t flags, uint16_t anim) {
    sor2_w16(rec + 0x10u, 0xFFFFu);
    sor2_w16(rec + 0x0Eu, player);
    sor2_w16(rec + 0x24u, 0x00E0u);
    sor2_w16(rec + 0x20u, x);
    sor2_w8(rec + REC_FLAGS, flags);
    sor2_w32(rec + 0x02u, sor2_r32(rec + 0x20u));
    sor2_w32(rec + 0x06u, sor2_r32(rec + 0x24u));
    sor2_w16(rec + 0x0Au, anim);
    sor2_w32(rec + 0x40u, 0u);
    sor2_w32(rec + 0x44u, 0u);
    sor2_w32(rec + 0x86u, 0u);
    sor2_w32(rec + 0x8Au, 0u);
    sor2_w16(rec + 0xA4u, 0x0003u);
    sor2_w16(rec + 0x4Eu, 0u);
    sor2_w16(rec + REC_CHOSEN, 0u);
    sor2_w8(rec + 0x32u, 0u);
}

/* $006D9A: the screen's set-up, on its first frame (interrupt masking
 * left out). */
static void select_set_up(void) {
    sor2_wait_frames(0u);
    display(false);
    sor2_w8(0xFFFFFC17u, 0xFFu);
    sor2_w8(0xFFFFFC3Fu, 0x00u);
    record_start(P1, 0x0001u, 0x0040u, 0x90u, 0x0180u);
    record_start(P2, 0x0000u, 0x0108u, 0x80u, 0x01D0u);
    sor2_w16(P2, 0x0036u);
    for (uint32_t i = 0; i < 0x2C0u; i++) sor2_w32(0xFFFFF100u + 4u * i, 0u);
    sor2_clear_screen();
    sor2_load_font();
    (void)sor2_decompress(0x034A98u, 0xFFFFA900u);
    /* The tiles just unpacked: the DMA's source registers are the six
     * bytes at $0073AC; with D5 = $60000001 the command goes out as $6000,
     * $0081 and then the long $60000081. */
    const uint8_t *regs = sor2_data(0x0073ACu, 6u);
    const uint32_t src = ((uint32_t)regs[5] << 16 | (uint32_t)regs[3] << 8 | regs[1]) << 1;
    dma_to_vram(0x940E9380u, sor2_be32(regs), sor2_be16(regs + 4), 0x60000081u, 0x60000081u, src & 0xFFFFFFu);
    dma_to_vram(0x94059300u, 0x969595F0u, 0x9701u, 0x60000082u, 0x60000002u, 0x032BE0u);
    dma_to_vram(0x94009380u, 0x96AF95D4u, 0x9701u, 0x70000082u, 0x70000002u, 0x035FA8u);
    sor2_load_palette(0x00753Eu);
    (void)sor2_draw_byte_map(0x00748Eu, 0x608E0003u, 0x19u, 0x01u, PICTURE_ATTR);
    sor2_draw_text_at(export_console() ? 0x0074C2u : 0x0074E4u);
    for (unsigned i = 0; i < 4u; i++) {
        (void)sor2_draw_byte_map(PORTRAIT_MAP[i], PORTRAIT_CMD[i], 7u, 7u, PORTRAIT_ATTR);
    }
    sor2_draw_text_at(0x007506u); /* POWER */
    sor2_draw_text_at(0x007510u); /* TECHNIQUE */
    sor2_draw_text_at(0x00751Eu); /* SPEED */
    sor2_draw_text_at(0x007528u); /* JUMP */
    sor2_draw_text_at(0x007532u); /* STAMINA */
    sor2_fade_palette(FADE_COLOURS, 0u, 0u, 0x000Fu);
    sor2_w16(P1 + REC_KIND, 0x0002u);
    sor2_w16(P2 + REC_KIND, 0x0004u);
    sor2_select_draw();
    sor2_wait_frames(0u);
    display(true);
    sor2_sound_request(SOUND_MUSIC);
}

/* $006B3A: a duel's options, a frame each until player 1 takes one
 * ($FC09 & $A0): first the stage ($FD12, 0-14 in twos, left and right
 * wrap round), its digit ('1' + $FD12 / 2 on the font's base $FC12)
 * written after the record at $0075B8; then the jump option ($FD14,
 * flipped by left or right), the record at $0075C4 or, when set, $0075D4. */
static void duel_options(void) {
    uint8_t pressed;
    do {
        sor2_wait_frames(0u);
        sor2_draw_text_at(DUEL_STAGE_TEXT);
        sor2_vdp_data((uint16_t)((uint16_t)(sor2_r16(DUEL_STAGE) >> 1) + 0x31u + sor2_r16(FONT_BASE)));
        if ((sor2_r8(P1_PRESSED) & PRESS_LEFT) != 0u) {
            sor2_w16(DUEL_STAGE, (uint16_t)((uint16_t)(sor2_r16(DUEL_STAGE) - 2u) & 0x000Eu));
            sor2_sound_request(SOUND_MOVE);
        }
        if ((sor2_r8(P1_PRESSED) & PRESS_RIGHT) != 0u) {
            sor2_w16(DUEL_STAGE, (uint16_t)((uint16_t)(sor2_r16(DUEL_STAGE) + 2u) & 0x000Eu));
            sor2_sound_request(SOUND_MOVE);
        }
        pressed = sor2_r8(P1_PRESSED);
    } while ((pressed & PRESS_TAKE) == 0u);
    sor2_sound_request(SOUND_PICK);
    do {
        sor2_wait_frames(0u);
        sor2_draw_text_at(sor2_r8(DUEL_NO_JUMP) != 0u ? DUEL_NO_JUMP_TEXT : DUEL_JUMP_TEXT);
        if ((sor2_r8(P1_PRESSED) & PRESS_SIDE) != 0u) {
            sor2_w8(DUEL_NO_JUMP, (uint8_t)~sor2_r8(DUEL_NO_JUMP));
            sor2_sound_request(SOUND_MOVE);
        }
        pressed = sor2_r8(P1_PRESSED);
    } while ((pressed & PRESS_TAKE) == 0u);
    sor2_sound_request(SOUND_PICK);
}

/* $006B26: both players have chosen. A duel ($FC18 = 2) first takes its
 * stage and jump options ($006B3A). */
static void select_done(void) {
    sor2_w8(FLAGS, (uint8_t)(sor2_r8(FLAGS) & ~FLAG_SHOWN));
    sor2_select_draw();
    if (sor2_r16(GAME_MODE) == 2u) duel_options();
    sor2_wait_frames(0x3Bu);
    display(false);
    sor2_wait_frames(0u);
    /* The faces at +$82 and the sixty-four words of each character's face
     * tiles to VRAM $FC00, $FC80 (interrupt masking left out). */
    sor2_w32(P1 + REC_NAME, 0x50880003u);
    sor2_w16(P1 + 0x82u, sor2_r16(0xFFFFFD06u));
    sor2_w16(P1 + 0x84u, 0x87F0u);
    sor2_w8(P1 + REC_FLAGS, 0u);
    sor2_w8(P1 + 0x49u, 0u);
    uint32_t tiles = sor2_be32(sor2_data(FACES + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(P1 + REC_KIND) << 1), 4u));
    sor2_vdp_ctrl32(0x7E000003u);
    const uint8_t *w = sor2_data(tiles, 128u);
    for (unsigned i = 0; i < 64u; i++) sor2_vdp_data(sor2_be16(w + 2u * i));
    sor2_w32(P2 + REC_NAME, 0x50B20003u);
    sor2_w16(P2 + 0x82u, 0xFFFFu);
    sor2_w16(P2 + 0x84u, 0x87F4u);
    sor2_w8(P2 + REC_FLAGS, 0u);
    sor2_w8(P2 + 0x49u, 0u);
    tiles = sor2_be32(sor2_data(FACES + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(P2 + REC_KIND) << 1), 4u));
    sor2_vdp_ctrl32(0x7E800003u);
    w = sor2_data(tiles, 128u);
    for (unsigned i = 0; i < 64u; i++) sor2_vdp_data(sor2_be16(w + 2u * i));
    if (sor2_r16(GAME_MODE) != 0u) sor2_w16(P2 + 0x82u, sor2_r16(0xFFFFFD06u));
    /* $006CCE: a duel's mode is $20, else the stage's $14. */
    sor2_sound_request(SOUND_DONE);
    sor2_w16(SCREEN_MODE, sor2_r16(GAME_MODE) == 2u ? MODE_DUEL : MODE_STAGE);
    sor2_fade_out(FADE_COLOURS, 0u, 0x000Fu, 2u);
}

/*
 * @routine $0069BE
 *
 * The character select screen's mode handler, once a frame from the main
 * loop ($000490): on its first call ($FC02 bit 7 clear, then set) the
 * screen's set-up; after, a frame wait and player 1's turn ($006A0C).
 * Once both records have chosen, the faces and the fade out to the stage
 * ($FC00 = $14), a duel's ($FC00 = $20) after its options ($006B3A).
 * Else player 2's turn in a game for two, or in a game for
 * one player 2's record marked chosen, and the redraw ($007126). Its
 * caller reads no register it leaves.
 */
void sor2_select_screen(void) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        select_set_up();
        return;
    }
    sor2_wait_frames(0u);
    sor2_select_turn(P1, P2, sor2_r8(P1_PRESSED));
    if ((uint8_t)(sor2_r8(P1 + REC_CHOSEN) & sor2_r8(P2 + REC_CHOSEN)) != 0u) {
        select_done();
        return;
    }
    if (sor2_r16(GAME_MODE) == 0u) {
        sor2_w8(P2 + REC_CHOSEN, 0xFFu);
    } else {
        sor2_select_turn(P2, P1, sor2_r8(P2_PRESSED));
    }
    sor2_select_draw();
}
