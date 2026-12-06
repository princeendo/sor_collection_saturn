/*
 * The best players screen (M2.2b): mode $28 of the main loop's table,
 * after a game over. "THE BEST 10 PLAYERS" and the ten rows of the score
 * table at $FFFD30, with each row's level or, after a press of A, its
 * K.O. count. Text goes to the VDP data port; the version register is
 * read through sor2_dev_read; the interrupt masking of the set-up and of
 * the table (ORI #$0700,SR, MOVE SR) is left out.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    MODE_FLAGS = 0xFFFFFC02u,  /* byte: bit 7 set once the screen is set up */
    MODE_SET_UP = 0x80u,
    SCREEN_MODE = 0xFFFFFC00u, /* word: the main loop's next mode */
    MODE_TITLE = 0x0000u,
    MODE_MENU = 0x0004u,
    COUNTDOWN = 0xFFFFFC04u,   /* word: frames until the title */
    COUNTDOWN_FRAMES = 0x0278u,
    P1_HELD = 0xFFFFFC08u,     /* byte: bit 4 holds the countdown */
    P1_PRESSED = 0xFFFFFC09u,  /* byte: bit 7 start, bit 6 A */
    P2_HELD = 0xFFFFFC0Au,
    P2_PRESSED = 0xFFFFFC0Bu,
    SHOW_KOS = 0xFFFFFCA0u,    /* byte: nonzero, K.O. counts for levels */
    KO_BCD = 0xFFFFFC94u,      /* long: the K.O. count in BCD */
    FONT_BASE = 0xFFFFFC12u,   /* word: the text's tile base */
    SCORES = 0xFFFFFD30u,      /* 10 rows of 16 bytes */
    ROW_SIZE = 0x10u,
    ROWS = 10u,
    MODE2_COPY = 0xFFFFFDF6u,  /* word: VDP register 1 as last written */
    MODE2_DISPLAY = 0x40u,
    VERSION = 0xA10001u,
    VERSION_EXPORT = 0x80u,
    TEXT_TITLE = 0x006578u,    /* positioned strings */
    TEXT_STARS = 0x006590u,
    TEXT_HEAD_LEVEL = 0x0065A8u,
    TEXT_HEAD_KOS = 0x0065D0u,
    TEXT_RANKS = 0x0065F8u,    /* ten in a row: "1ST" to "10TH" */
    NAMES_EXPORT = 0x00666Au,  /* 6 characters at 8-byte steps */
    NAMES_JAPAN = 0x00664Au,
    LEVELS = 0x00646Eu,        /* 9 characters at 16-byte steps */
    COLOURS = 0x00668Au,
    SPACE = 0x20u,
    SOUND_DONE = 0x0001u,
    SOUND_SCREEN = 0x010Bu,
};

/* The display off or on: bit 6 of $FFFDF7, then $FFFDF6 to the VDP. */
static void display(bool on) {
    const uint8_t low = sor2_r8(MODE2_COPY + 1u);
    sor2_w8(MODE2_COPY + 1u, (uint8_t)(on ? low | MODE2_DISPLAY : low & ~MODE2_DISPLAY));
    sor2_vdp_ctrl(sor2_r16(MODE2_COPY));
}

/* One character (a byte, high byte clear) plus the tile base. */
static void put_char(uint8_t c) {
    sor2_vdp_data((uint16_t)(c + sor2_r16(FONT_BASE)));
}

/* `n` characters from `src`: the ROM's, or RAM's at $FF0000 up. */
static void put_chars(uint32_t src, unsigned n) {
    if (src >= 0xFF0000u) {
        for (unsigned i = 0; i < n; i++) put_char(sor2_r8(src + i));
    } else {
        const uint8_t *text = sor2_data(src, n);
        for (unsigned i = 0; i < n; i++) put_char(text[i]);
    }
}

/* $001AF2 for a record in a run of them: its command and text, and the
 * address past its zero, where the next record starts (the A0 it leaves). */
static uint32_t text_record(uint32_t rec) {
    sor2_vdp_ctrl32(sor2_be32(sor2_data(rec, 4u)));
    uint32_t p = rec + 4u;
    for (uint8_t c; (c = sor2_data(p++, 1u)[0]) != 0u;) put_char(c);
    return p;
}

/* `count` (a word) in BCD, to six digits: the loop at $0064DE adds BCD 1
 * count times with ABCD from $00651C; a count of 0 or $8001-$FFFF makes
 * its SUBQ #1 negative and skips it. */
static void ko_bcd(uint16_t count) {
    sor2_w32(KO_BCD, 0u);
    uint32_t n = (int16_t)(uint16_t)(count - 1u) < 0 ? 0u : count;
    for (unsigned i = 0; i < 3u; i++) {
        const uint8_t lo = (uint8_t)(n % 10u);
        n /= 10u;
        const uint8_t hi = (uint8_t)(n % 10u);
        n /= 10u;
        sor2_w8(KO_BCD + 2u - i, (uint8_t)(hi << 4 | lo));
    }
}

/*
 * @inside $006360
 * @inside $006520
 *
 * The table: $FFFC04 = $278, the header with LEVEL ($FFFCA0 clear) or
 * K.O., then each row of $FFFD30: its rank (the next record from
 * $0065F8), a space, the score's three BCD bytes ($006520, the same as
 * $008F36, which leaves A2 three on), two spaces, the round (byte 3 / 2
 * as a digit, a 9 shown as ':'), two spaces, the name (byte 4 << 2 into
 * $00666A, or $00664A on a Japanese console), the initials (bytes 5-7),
 * two spaces, and the level (byte 8 << 3 into $00646E, 9 characters) or a
 * space, the K.O. count (word 10, $FFFC94 in BCD) and two spaces. The
 * shifts are a byte's: their high bits fall off.
 */
static void best_table(void) {
    sor2_w16(COUNTDOWN, COUNTDOWN_FRAMES);
    const bool kos = sor2_r8(SHOW_KOS) != 0u;
    sor2_draw_text_at(kos ? TEXT_HEAD_KOS : TEXT_HEAD_LEVEL);
    const bool export = (sor2_dev_read(VERSION, 1u) & VERSION_EXPORT) != 0u;
    const uint32_t names = export ? NAMES_EXPORT : NAMES_JAPAN;
    uint32_t rank = TEXT_RANKS;
    for (unsigned row = 0; row < ROWS; row++) {
        const uint32_t r = SCORES + ROW_SIZE * row;
        rank = text_record(rank);
        put_char(SPACE);
        sor2_draw_bcd6(r, 0xC00000u);
        put_char(SPACE);
        put_char(SPACE);
        uint8_t round = (uint8_t)((uint8_t)((int8_t)sor2_r8(r + 3u) >> 1) + 0x31u);
        put_char(round == 0x39u ? 0x3Au : round);
        put_char(SPACE);
        put_char(SPACE);
        put_chars(names + (uint8_t)(sor2_r8(r + 4u) << 2), 6u);
        put_chars(r + 5u, 3u);
        put_char(SPACE);
        put_char(SPACE);
        if (!kos) {
            put_chars(LEVELS + (uint8_t)(sor2_r8(r + 8u) << 3), 9u);
        } else {
            put_char(SPACE);
            ko_bcd(sor2_r16(r + 10u));
            sor2_draw_bcd6(KO_BCD, 0xC00000u);
            put_char(SPACE);
            put_char(SPACE);
        }
    }
}

/* $0062B8: the set-up, on the mode's first call: the display off, a
 * frame, the sound 1, $FFFC17 cleared, the screen ($00164C) and font
 * ($001C40), a frame, the title and stars, the objects $FFEF00-$FFFBFF
 * cleared, the levels shown, the table, a frame, the display on, the sound
 * $10B and the colours faded in ($001824, which the original jumps to). */
static void best_set_up(void) {
    display(false);
    sor2_wait_frames(0u);
    sor2_sound_request(SOUND_DONE);
    sor2_w8(0xFFFFFC17u, 0u);
    sor2_clear_screen();
    sor2_load_font();
    sor2_wait_frames(0u);
    sor2_draw_text_at(TEXT_TITLE);
    sor2_draw_text_at(TEXT_STARS);
    for (uint32_t i = 0; i < 0x340u; i++) sor2_w32(0xFFFFEF00u + 4u * i, 0u);
    sor2_w8(SHOW_KOS, 0u);
    best_table();
    sor2_wait_frames(0u);
    display(true);
    sor2_sound_request(SOUND_SCREEN);
    sor2_fade_in(COLOURS, 0u, 0x3Fu, 4u);
}

/*
 * @routine $006264
 *
 * The best players screen, mode $28's handler, once a frame from the main
 * loop ($000490). On its first call ($FC02 bit 7 clear, then set) the
 * set-up ($0062B8). Then a frame ($001A18) and the pads: either player's
 * press of A (bit 6 of $FFFC09 | $FFFC0B) swaps levels and K.O. counts
 * ($FFFCA0) and draws the table again ($006360, which the original jumps
 * to); either holding C (bit 4 of $FFFC08 | $FFFC0A) holds the screen; a
 * press of start goes to the game mode menu ($FFFC00 = 4); otherwise
 * $FFFC04 counts down to the title ($FFFC00 = 0). Its caller reads no
 * register it leaves.
 */
void sor2_best_players_screen(void) {
    const uint8_t flags = sor2_r8(MODE_FLAGS);
    sor2_w8(MODE_FLAGS, (uint8_t)(flags | MODE_SET_UP));
    if ((flags & MODE_SET_UP) == 0u) {
        best_set_up();
        return;
    }
    sor2_wait_frames(0u);
    const uint8_t pressed = (uint8_t)(sor2_r8(P1_PRESSED) | sor2_r8(P2_PRESSED));
    const uint8_t held = (uint8_t)(sor2_r8(P1_HELD) | sor2_r8(P2_HELD));
    if ((pressed & 0x40u) != 0u) {
        sor2_w8(SHOW_KOS, (uint8_t)~sor2_r8(SHOW_KOS));
        best_table();
        return;
    }
    if ((held & 0x10u) != 0u) return;
    if ((pressed & 0x80u) != 0u) {
        sor2_w16(SCREEN_MODE, MODE_MENU);
        return;
    }
    sor2_w16(COUNTDOWN, (uint16_t)(sor2_r16(COUNTDOWN) - 1u));
    if (sor2_r16(COUNTDOWN) == 0u) sor2_w16(SCREEN_MODE, MODE_TITLE);
}
