/*
 * A player's game over (M2.2b): the high-score check and its initials
 * entry, the continue prompt, and the blinking GAME OVER of a player out
 * of the game. The state handlers here are slots of the player state
 * tables that $00B4CC and $00B44E dispatch through (sor2_stage_dispatch.c)
 * with the player in A2, the other player in A1 and the buttons in D7.W;
 * the dispatchers go on to $001B3C and code that loads every register it
 * reads, so the handlers return nothing.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_KIND = 0x0Cu,       /* word: the character, 0-6 in twos */
    OBJ_3A = 0x3Au,         /* word: the entry's letter place (0, 2, 4; 6 done);
                               byte: the continue prompt's choice (0 yes) */
    OBJ_KOS = 0x4Cu,        /* word: K.O.s since the last join or continue */
    OBJ_TABLE_AT = 0x54u,   /* word: the table offset of the new entry */
    OBJ_LETTER = 0x72u,     /* word: the letter under the cursor, 0-$20 */
    OBJ_HUD_CMD = 0x74u,    /* long: VDP write command of the player's HUD */
    OBJ_SCORE = 0x96u,      /* three BCD bytes */
    OBJ_CONTINUES = 0xA4u,  /* word */
    OBJ_INITIALS = 0xB8u,   /* three bytes */
    OBJ_IDLE = 0xBCu,       /* word: frames with no button */
    PLAYER1 = 0xFFFFEF00u,
    CURSOR1 = 0xFFFFFA00u,  /* the continue prompt's cursor objects */
    CURSOR2 = 0xFFFFFA20u,
    STAGE = 0xFFFFFC42u,    /* word; its low byte $FFFC43 */
    FONT_BASE = 0xFFFFFC12u, /* word: the text tiles' base */
    OTHER_MODE = 0xFFFFFC6Du, /* byte */
    TABLE_6B = 0xFFFFFC6Bu, /* byte: copied to the table */
    TABLE = 0xFFFFFD30u,    /* the high scores: ten entries of 16 bytes */
    TABLE_ENTRIES = 10u,
    TABLE_ENTRY = 16u,
    TABLE_END = 0xFFFFFDD0u,
    VDP_DATA = 0x00C00000u,
    BLANK_TILE = 0x0780u,
    TEXT_CONTINUE = 0x00BA62u, /* "CONTINUE" */
    TEXT_GAME_OVER = 0x00BA6Cu, /* "GAME OVER" */
    TEXT_NEW_GAME = 0x00BA76u, /* "NEW GAME" */
    TEXT_NAME = 0x00BA80u,  /* "    NAME         " */
    TEXT_STARS = 0x00BA92u, /* "    ****   ***   " */
    TEXT_BLANK = 0x00B5D0u, /* spaces */
    LETTERS = 0x00B966u,    /* "ABCDEFGHIJKLMNOPQRSTUVWXYZ!?:,.[ " */
    LETTER_END = 0x1Fu,     /* '[': the entry is done */
    LETTER_LAST = 0x20u,
    END_CHAR = 0x5Bu,       /* '[', shown as a space in the initials */
    IDLE_LIMIT = 0x0708u,   /* 30 s */
    STAGE_ENDING = 0x10u,
    STATE_OUT = 0x3Au,
    STATE_CONTINUE = 0x38u,
    STATE_ENTRY = 0x3Cu,
    SOUND_MOVE = 0x0437u,
    SOUND_PICK = 0x0438u,
};

/* The VDP write command `cmd`, then the text at `text` ($001AFC). */
static void text_at(uint32_t cmd, uint32_t text) {
    sor2_vdp_ctrl32(cmd);
    sor2_draw_text(text, VDP_DATA);
}

/* The 68000's CMPM.B loop over three bytes: the score of `self` against
 * the entry at `entry`: >0 higher, <0 lower, 0 equal (unsigned bytes). */
static int score_vs(uint32_t self, uint32_t entry) {
    for (uint32_t i = 0; i < 3u; i++) {
        const uint8_t s = sor2_r8(self + OBJ_SCORE + i);
        const uint8_t e = sor2_r8(entry + i);
        if (s != e) return s > e ? 1 : -1;
    }
    return 0;
}

/*
 * @inside $00BAA4
 * @inside $00BA92 (the manifest's range from there holds the text
 * "    ****" that $00B9CE points A0 at, then this check)
 *
 * $00BAA4, which $00B988 and $0082BE call: C set when the score of `self` is higher than any of the ten
 * table entries at $FFFD30 (the first three bytes of each). Its callers
 * read C alone.
 */
bool sor2_score_ranks(uint32_t self) {
    for (uint32_t e = 0; e < TABLE_ENTRIES; e++) {
        if (score_vs(self, TABLE + e * TABLE_ENTRY) > 0) return true;
    }
    return false;
}

/*
 * @routine $00BAD4
 *
 * Put the score of `self` (A2) into the high-score table at $FFFD30: +$54
 * = the offset of the first entry it beats (higher than its first three
 * bytes), or $A0 after the tenth when none. At a place found, the entries
 * from there move down one (16 bytes each, long by long from the end, the
 * last one dropped) unless it is the last, and the entry gets the score
 * word +$96 and byte +$98, the stage byte $FFFC43, the kind byte +$0D,
 * the initials +$B8-+$BA, $FFFC6B, 0 and the word +$4C. Its callers
 * ($00B9D8, the end of the initials entry) read no register it leaves.
 */
void sor2_score_insert(uint32_t self) {
    sor2_w16(self + OBJ_TABLE_AT, 0u);
    uint32_t e = 0;
    for (; e < TABLE_ENTRIES; e++) {
        if (score_vs(self, TABLE + e * TABLE_ENTRY) > 0) break;
        sor2_w16(self + OBJ_TABLE_AT, (uint16_t)(sor2_r16(self + OBJ_TABLE_AT) + TABLE_ENTRY));
    }
    if (e == TABLE_ENTRIES) return;
    const uint16_t at = sor2_r16(self + OBJ_TABLE_AT);
    const uint16_t left = (uint16_t)(0x90u - at);
    if (left != 0u) {
        uint32_t to = TABLE_END;
        for (uint16_t n = (uint16_t)(((int16_t)left >> 4) - 1); n != 0xFFFFu; n--) {
            for (unsigned i = 0; i < 4u; i++) {
                const uint32_t v = sor2_r32(to - 0x14u);
                to -= 4u;
                sor2_w32(to, v);
            }
        }
    }
    uint32_t p = TABLE + (uint32_t)(int32_t)(int16_t)at;
    sor2_w16(p, sor2_r16(self + OBJ_SCORE));
    sor2_w8(p + 2u, sor2_r8(self + OBJ_SCORE + 2u));
    sor2_w8(p + 3u, sor2_r8(STAGE + 1u));
    sor2_w8(p + 4u, sor2_r8(self + OBJ_KIND + 1u));
    sor2_w8(p + 5u, sor2_r8(self + OBJ_INITIALS));
    sor2_w8(p + 6u, sor2_r8(self + OBJ_INITIALS + 1u));
    sor2_w8(p + 7u, sor2_r8(self + OBJ_INITIALS + 2u));
    sor2_w8(p + 8u, sor2_r8(TABLE_6B));
    sor2_w8(p + 9u, 0u);
    sor2_w16(p + 10u, sor2_r16(self + OBJ_KOS));
}

/*
 * $00B9DC, the end of the game over (from $00B988, and after the table
 * entry from $00B9D8): in the ending stage ($FFFC42 = $10), state 0 and
 * the panel blanked ($0080B0). With no continues left (+$A4 = 0): +$A4 =
 * $FFFF, state $3A, the panel blanked. Otherwise state $38 (the continue
 * prompt), the panel blanked, the choice +$3A (a byte) = 0, "CONTINUE" at
 * +$74 + $00020000 with a blank tile and the continues digit (+$A4 + $30
 * + the font base) after it, and a row below ($01000000 more) "GAME OVER",
 * or "NEW GAME" with $FFFC6D set.
 */
static void continue_or_out(uint32_t self) {
    if (sor2_r16(STAGE) == STAGE_ENDING) {
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_panel_blank(self);
        return;
    }
    if (sor2_r16(self + OBJ_CONTINUES) == 0u) {
        sor2_w16(self + OBJ_CONTINUES, 0xFFFFu);
        sor2_w16(self + OBJ_STATE, STATE_OUT);
        sor2_panel_blank(self);
        return;
    }
    sor2_w16(self + OBJ_STATE, STATE_CONTINUE);
    sor2_panel_blank(self);
    sor2_w8(self + OBJ_3A, 0u);
    const uint32_t cmd = sor2_r32(self + OBJ_HUD_CMD) + 0x00020000u;
    text_at(cmd, TEXT_CONTINUE);
    sor2_vdp_data(BLANK_TILE);
    sor2_vdp_data((uint16_t)(sor2_r16(self + OBJ_CONTINUES) + 0x30u + sor2_r16(FONT_BASE)));
    text_at(cmd + 0x01000000u, sor2_r8(OTHER_MODE) != 0u ? TEXT_NEW_GAME : TEXT_GAME_OVER);
}

/* $00B9D8: the score into the table ($00BAD4), then $00B9DC. */
static void entry_done(uint32_t self) {
    sor2_score_insert(self);
    continue_or_out(self);
}

/*
 * @routine $00B988
 *
 * The player `self` (A2) has no lives left. A score higher than a table
 * entry ($00BAA4): state $3C (the initials entry), +$3A, +$72 and +$BC
 * cleared, its lives and panel ($001CC4), and at +$74 + $00FA0000
 * "    NAME" and a row below "    ****   ***". Otherwise the continue
 * prompt or out of the game ($00B9DC). Its callers ($00BB9C, $008410,
 * both jumps) read no register it leaves.
 */
void sor2_game_over(uint32_t self) {
    if (!sor2_score_ranks(self)) {
        continue_or_out(self);
        return;
    }
    sor2_w16(self + OBJ_STATE, STATE_ENTRY);
    sor2_w16(self + OBJ_3A, 0u);
    sor2_w16(self + OBJ_LETTER, 0u);
    sor2_w16(self + OBJ_IDLE, 0u);
    sor2_draw_lives(self);
    const uint32_t cmd = sor2_r32(self + OBJ_HUD_CMD) + 0x00FA0000u;
    text_at(cmd, TEXT_NAME);
    text_at(cmd + 0x00800000u, TEXT_STARS);
}

/*
 * @routine $00B522
 *
 * The player `self` (A2) out of the game: its blink count +$3A counts up;
 * "GAME OVER" at +$74 + $00820000 while bits 4-5 of the count are not
 * both clear, else blank text at $00060000 less.
 */
void sor2_player_out(uint32_t self) {
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_3A) + 1u);
    sor2_w16(self + OBJ_3A, count);
    uint32_t cmd = sor2_r32(self + OBJ_HUD_CMD) + 0x00820000u;
    uint32_t text = TEXT_GAME_OVER;
    if ((count & 0x30u) == 0u) {
        cmd -= 0x00060000u;
        text = TEXT_BLANK;
    }
    text_at(cmd, text);
}

/*
 * @routine $00B742
 *
 * The continue prompt of `self` (A2), with the other player `other` (A1)
 * and the buttons `buttons` (D7.W). A, B, C or start (bits 4-7): the
 * cursor object ($FFFA00, player 2 $FFFA20) +$1E cleared; on yes (the
 * choice +$3A, a byte, 0) the player joins again ($00B776), on no +$A4 =
 * $FFFF, state $3A and the panel blanked ($0080B0). Otherwise up or down
 * (bits 0-1) sounds $0437 and flips the choice; then the cursor: +$0A =
 * $0780, +$0C = $96, +$10 = $FFFF, +$0E = 0, +$1E = $10, X +$02 = $1C
 * (player 2 $C4), Y +$06 = 8 on yes, $18 on no.
 */
void sor2_player_continue(uint32_t self, uint32_t other, uint16_t buttons) {
    const uint32_t cursor = self == PLAYER1 ? CURSOR1 : CURSOR2;
    if ((buttons & 0xF0u) != 0u) {
        sor2_w8(cursor + 0x1Eu, 0u);
        if (sor2_r8(self + OBJ_3A) == 0u) {
            sor2_player_join(self, other);
            return;
        }
        sor2_w16(self + OBJ_CONTINUES, 0xFFFFu);
        sor2_w16(self + OBJ_STATE, STATE_OUT);
        sor2_panel_blank(self);
        return;
    }
    if ((buttons & 0x03u) != 0u) {
        sor2_sound_request(SOUND_MOVE);
        sor2_w8(self + OBJ_3A, (uint8_t)~sor2_r8(self + OBJ_3A));
    }
    const uint16_t y = sor2_r8(self + OBJ_3A) != 0u ? 0x18u : 0x08u;
    sor2_w16(cursor + 0x0Au, BLANK_TILE);
    sor2_w16(cursor + 0x0Cu, 0x96u);
    sor2_w16(cursor + 0x10u, 0xFFFFu);
    sor2_w16(cursor + 0x0Eu, 0u);
    sor2_w8(cursor + 0x1Eu, 0x10u);
    sor2_w16(cursor + 0x02u, self == PLAYER1 ? 0x1Cu : 0xC4u);
    sor2_w16(cursor + 0x06u, y);
}

/*
 * @routine $00B83E
 *
 * The initials entry of `self` (A2), with the buttons `buttons` (D7.W).
 * A button (the low byte not 0) clears the idle count +$BC; it counts up
 * and at $708 (30 s) the entry ends ($00B9D8: the table entry, then the
 * continue prompt). Until all three letters are in (+$3A = 6): right (bit
 * 3) and left (bit 2) move the letter +$72 through 0-$20, wrapping, with
 * sound $0437. A (bit 5): on the END letter ($1F) the entry ends;
 * otherwise the place +$3A moves on by 2 with sound $0438, and on the
 * last the letter becomes END. B (bit 4): a space ($20) at the place when
 * it is not 6, and the place back by 2 when not 0. Then the place's two
 * tiles: the VDP command $51800003 + (($18 for player 1, $42 for player 2)
 * + +$3A) << 16, the letter's tile (LETTERS[+$72] + the font base) stored
 * into the initials (+$B8 + place / 2; END as a space) while the place is
 * not 6, and a space tile after it.
 */
void sor2_player_initials(uint32_t self, uint16_t buttons) {
    if ((buttons & 0xFFu) != 0u) sor2_w16(self + OBJ_IDLE, 0u);
    const uint16_t idle = (uint16_t)(sor2_r16(self + OBJ_IDLE) + 1u);
    sor2_w16(self + OBJ_IDLE, idle);
    if (idle == IDLE_LIMIT) {
        entry_done(self);
        return;
    }
    if (sor2_r16(self + OBJ_3A) != 6u) {
        if ((buttons & 0x08u) != 0u) {
            sor2_sound_request(SOUND_MOVE);
            const uint16_t l = (uint16_t)(sor2_r16(self + OBJ_LETTER) + 1u);
            sor2_w16(self + OBJ_LETTER, l);
            if (l == LETTER_LAST + 1u) sor2_w16(self + OBJ_LETTER, 0u);
        }
        if ((buttons & 0x04u) != 0u) {
            sor2_sound_request(SOUND_MOVE);
            const uint16_t l = (uint16_t)(sor2_r16(self + OBJ_LETTER) - 1u);
            sor2_w16(self + OBJ_LETTER, l);
            if ((int16_t)l < 0) sor2_w16(self + OBJ_LETTER, LETTER_LAST);
        }
    }
    if ((buttons & 0x20u) != 0u) {
        if (sor2_r16(self + OBJ_LETTER) == LETTER_END) {
            entry_done(self);
            return;
        }
        sor2_w16(self + OBJ_3A, (uint16_t)(sor2_r16(self + OBJ_3A) + 2u));
        sor2_sound_request(SOUND_PICK);
        if (sor2_r16(self + OBJ_3A) == 6u) sor2_w16(self + OBJ_LETTER, LETTER_END);
    }
    if ((buttons & 0x10u) != 0u) {
        const uint16_t place = sor2_r16(self + OBJ_3A);
        if (place != 6u) {
            const uint16_t at = (uint16_t)(((int16_t)place >> 1) + OBJ_INITIALS);
            sor2_w8(self + (uint32_t)(int32_t)(int16_t)at, 0x20u);
        }
        if (sor2_r16(self + OBJ_3A) != 0u) sor2_w16(self + OBJ_3A, (uint16_t)(sor2_r16(self + OBJ_3A) - 2u));
    }
    const uint16_t col = (uint16_t)((self == PLAYER1 ? 0x18u : 0x42u) + sor2_r16(self + OBJ_3A));
    const uint32_t d1 = (uint32_t)(int32_t)(int16_t)col;
    sor2_vdp_ctrl32(0x51800003u + ((d1 << 16) | (d1 >> 16)));
    const uint8_t letter = *sor2_data(LETTERS + (uint32_t)(int32_t)(int16_t)sor2_r16(self + OBJ_LETTER), 1u);
    const uint16_t place = sor2_r16(self + OBJ_3A);
    if (place != 6u) {
        const uint32_t at = self + (uint32_t)(int32_t)(int16_t)(uint16_t)(((int16_t)place >> 1) + OBJ_INITIALS);
        sor2_w8(at, letter == END_CHAR ? 0x20u : letter);
    }
    sor2_vdp_data((uint16_t)(letter + sor2_r16(FONT_BASE)));
    sor2_vdp_data((uint16_t)(0x20u + sor2_r16(FONT_BASE)));
}
