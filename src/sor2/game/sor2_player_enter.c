/*
 * A player entering play ($007E9C) or the next area ($007EF6): its object
 * reset to drop in from above the screen or walk in, its HUD panel drawn,
 * or with no lives its panel blanked (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,       /* word */
    OBJ_SCREEN_X = 0x02u,    /* word */
    OBJ_SCREEN_Y = 0x06u,    /* word */
    OBJ_KIND = 0x0Cu,        /* word: the character, 0-6 in twos */
    OBJ_ANIM = 0x0Eu,        /* word */
    OBJ_10 = 0x10u,          /* word */
    OBJ_1E = 0x1Eu,          /* byte */
    OBJ_X = 0x20u,           /* word */
    OBJ_Y = 0x24u,           /* word */
    OBJ_SPEED_2A = 0x2Au,    /* long */
    OBJ_SPEED_Y = 0x2Eu,     /* long */
    OBJ_FLAGS_32 = 0x32u,    /* byte */
    OBJ_SPEED_X = 0x40u,     /* long */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,    /* byte */
    OBJ_FLAGS_49 = 0x49u,    /* byte */
    OBJ_4A = 0x4Au,          /* byte */
    OBJ_50 = 0x50u,          /* word */
    OBJ_52 = 0x52u,          /* byte */
    OBJ_58 = 0x58u,          /* byte */
    OBJ_59 = 0x59u,          /* byte */
    OBJ_OFFSET_X = 0x5Au,    /* long */
    OBJ_HEIGHT = 0x5Eu,      /* long; its high word the height */
    OBJ_66 = 0x66u,          /* word */
    OBJ_68 = 0x68u,          /* word */
    OBJ_HALF_DEPTH = 0x6Au,  /* word */
    OBJ_VDP_CMD = 0x74u,     /* long: the HUD panel's VDP write command */
    OBJ_HEALTH = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,       /* word: below 0, out of the game */
    OBJ_HOLDING = 0x86u,     /* long */
    OBJ_HELD_BY = 0x8Au,     /* long */
    OBJ_BAR_CELLS = 0x90u,   /* word */
    OBJ_99 = 0x99u,          /* byte: redraw the score */
    OBJ_9A = 0x9Au,          /* byte */
    OBJ_COMBO = 0x9Cu,       /* word */
    OBJ_TIMER = 0x9Eu,       /* byte */
    OBJ_9F = 0x9Fu,          /* byte */
    OBJ_A6 = 0xA6u,          /* byte */
    OBJ_A7 = 0xA7u,          /* byte */
    OBJ_BAR_HEALTH = 0xA8u,  /* word */
    OBJ_AE = 0xAEu,          /* word */
    PLAYER1 = 0xFFFFEF00u,
    CAMERA_X = 0xFFFFFC22u,  /* word */
    CAMERA_Y = 0xFFFFFC26u,  /* word */
    STAGE = 0xFFFFFC42u,     /* word */
    AREA = 0xFFFFFC44u,      /* word */
    GAME_MODE = 0xFFFFFC18u, /* word: 2, the duel */
    KIND_SIZES = 0x007ED6u,  /* four words by kind * 4: +$66, +$68, +$6A */
    AREA_ENTRIES = 0x0080E8u, /* by stage: a word offset to its areas' entry kinds */
    BLANK_TILE = 0x0780u,
};

/*
 * The original's rows of blank tiles: with interrupts masked (MOVE SR,
 * ORI #$0700; masking has no meaning here and is left out), `rows` rows
 * from the VDP write command `cmd`, a row down ($00800000) each, of 17
 * words BLANK_TILE (DBF from $10).
 */
static void blank_rows(uint32_t cmd, unsigned rows) {
    for (unsigned r = 0; r < rows; r++) {
        sor2_vdp_ctrl32(cmd);
        for (unsigned i = 0; i < 17u; i++) sor2_vdp_data(BLANK_TILE);
        cmd += 0x00800000u;
    }
}

static uint16_t kind_size(uint16_t i) { return sor2_be16(sor2_data((uint32_t)(KIND_SIZES + (int32_t)(int16_t)i), 2u)); }

/* $0080B0: the panel blanked, four rows from +$74 - $00060000. */
static void blank_panel(uint32_t self) { blank_rows(sor2_r32(self + OBJ_VDP_CMD) - 0x00060000u, 4u); }

/*
 * The shared ending from $007FCC: the player placed at X `x`, Y `y` (+ $40
 * in stage 4 area 8, + $80 in stage 8 area 6; less the camera X, plus the
 * camera Y and the height), its flags cleared, its lives and panel drawn
 * (or only the panel in the duel), its score, and two blank rows.
 */
static void enter_at(uint32_t self, uint16_t x, uint16_t y) {
    if (sor2_r16(STAGE) == 4u && sor2_r16(AREA) == 8u) x = (uint16_t)(x + 0x40u);
    if (sor2_r16(STAGE) == 8u && sor2_r16(AREA) == 6u) x = (uint16_t)(x + 0x80u);
    sor2_w16(self + OBJ_10, 0xFFFFu);
    sor2_w32(self + OBJ_OFFSET_X, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_DEPTH, 0u);
    const uint16_t sx = (uint16_t)(x - sor2_r16(CAMERA_X));
    sor2_w16(self + OBJ_X, sx);
    sor2_w16(self + OBJ_SCREEN_X, sx);
    const uint16_t sy = (uint16_t)(sor2_r16(CAMERA_Y) + y);
    sor2_w16(self + OBJ_Y, sy);
    sor2_w16(self + OBJ_SCREEN_Y, (uint16_t)(sy + sor2_r16(self + OBJ_HEIGHT)));
    sor2_w16(self + OBJ_10, 0xFFFFu);
    sor2_w8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w8(self + OBJ_1E, 0x9Cu);
    sor2_w8(self + OBJ_FLAGS_48, 0u);
    sor2_w16(self + OBJ_COMBO, 0u);
    sor2_w8(self + OBJ_TIMER, 0u);
    sor2_w8(self + OBJ_9F, 0u);
    sor2_w16(self + OBJ_AE, 0u);
    sor2_w32(self + OBJ_HOLDING, 0u);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w8(self + OBJ_4A, 0u);
    sor2_w8(self + OBJ_A6, 0u);
    sor2_w8(self + OBJ_9A, 0xFFu);
    sor2_w8(self + OBJ_A7, 0u);
    sor2_w8(self + OBJ_FLAGS_32, 0u);
    sor2_w8(self + OBJ_58, 0u);
    sor2_w8(self + OBJ_59, 0u);
    sor2_w8(self + OBJ_52, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    if (sor2_r16(GAME_MODE) != 2u) {
        sor2_draw_lives(self);
    } else {
        sor2_draw_panel(self, 0x87D187DAu);
    }
    sor2_w8(self + OBJ_99, 0xFFu);
    sor2_draw_score(self);
    blank_rows(sor2_r32(self + OBJ_VDP_CMD) + 0x00FA0000u, 2u);
}

/* $007FAE: at the start place, X $48, Y $D8 for player 1 ($FFEF00), $38,
 * $C8 for player 2. */
static void enter_at_start(uint32_t self) {
    uint16_t x = 0x48u;
    uint16_t y = 0xD8u;
    if (self != PLAYER1) {
        x = 0x38u;
        y = 0xC8u;
    }
    enter_at(self, x, y);
}

/* $007F9A: dropping in from above the screen (height $FF000000,
 * animation $23, state $32) at the start place. */
static void drop_in(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, 0xFF000000u);
    sor2_w16(self + OBJ_ANIM, 0x23u);
    sor2_w16(self + OBJ_STATE, 0x32u);
    enter_at_start(self);
}

/*
 * @routine $007E9C
 *
 * The player `self` (A2) enters play. Lives +$82 below 0 (signed): only
 * four blank rows over its panel, from +$74 - $00060000 (the original's
 * $0080B0, which $00B772 also jumps to). Otherwise its sizes +$66, +$68,
 * +$6A from KIND_SIZES by kind * 4, +$50 = $78, +$90 = $0C, health +$80 =
 * $68, +$A8 = 0; it drops in from above (height +$5E = $FF000000,
 * animation $23, state $32) at X $48, Y $D8 for player 1 ($FFEF00) or
 * $38, $C8 for player 2, X + $40 in stage 4 area 8 and + $80 in stage 8
 * area 6 ($FFFC42, $FFFC44), less the camera X $FFFC22 (into +$20 and
 * +$02) and plus the camera Y $FFFC26 (+$24, and with the height +$06);
 * speeds, offsets and the flags it uses cleared (+$49 = $80, +$1E = $9C,
 * +$9A = $FF). Then its lives and panel ($001CC4), or only the panel
 * ($001CE8, bar tiles $87D1, $87DA) in the duel ($FFFC18 = 2), the score
 * ($001B3C with +$99 set) and two blank rows from +$74 + $00FA0000. Its
 * callers ($00612E, $007E0C, $00B606, $0105BE, $010892 and others) read
 * no register it leaves (D0-D3, D6, D7, A1).
 */
void sor2_player_enter(uint32_t self) {
    if ((int16_t)sor2_r16(self + OBJ_LIVES) < 0) {
        blank_panel(self);
        return;
    }
    const uint16_t i = (uint16_t)(sor2_r16(self + OBJ_KIND) << 2);
    sor2_w16(self + OBJ_66, kind_size(i));
    sor2_w16(self + OBJ_68, kind_size((uint16_t)(i + 2u)));
    sor2_w16(self + OBJ_HALF_DEPTH, kind_size((uint16_t)(i + 4u)));
    sor2_w16(self + OBJ_50, 0x78u);
    sor2_w16(self + OBJ_BAR_CELLS, 0x0Cu);
    sor2_w16(self + OBJ_HEALTH, 0x68u);
    sor2_w16(self + OBJ_BAR_HEALTH, 0u);
    drop_in(self);
}

/*
 * @routine $007EF6
 *
 * The player `self` (A2) enters the next area. Lives +$82 below 0
 * (signed): its panel blanked ($0080B0) and nothing else. Otherwise
 * height +$5E = 0, animation 1, state 2, and the area's entry kind: the
 * word at area $FFFC44 in the table at AREA_ENTRIES + stage $FFFC42 +
 * (the signed word there). Kind 0: it drops in as $007E9C does ($007F9A);
 * 1: at the start place ($007FAE); 2: X -$28 (player 2 -$38); 3: X $A8
 * ($98); others: X $50, Y $B8 for player 1, X $F0, Y $B8 and animation 0
 * for player 2. Y is $D8 for player 1 and $C8 for player 2 in kinds 2
 * and 3. Then the shared ending of $007E9C (from $007FCC). Its callers
 * ($00A4DA, $00A4EA) restore every register they use.
 */
void sor2_player_next_area(uint32_t self) {
    if ((int16_t)sor2_r16(self + OBJ_LIVES) < 0) {
        blank_panel(self);
        return;
    }
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_ANIM, 1u);
    sor2_w16(self + OBJ_STATE, 2u);
    const uint32_t at = (uint32_t)(AREA_ENTRIES + (int32_t)(int16_t)sor2_r16(STAGE));
    const uint32_t table = (uint32_t)(at + (int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
    const uint16_t kind = sor2_be16(sor2_data((uint32_t)(table + (int32_t)(int16_t)sor2_r16(AREA)), 2u));
    const bool p1 = self == PLAYER1;
    switch (kind) {
    case 0u:
        drop_in(self);
        return;
    case 1u:
        enter_at_start(self);
        return;
    case 2u:
        enter_at(self, p1 ? 0xFFD8u : 0xFFC8u, p1 ? 0xD8u : 0xC8u);
        return;
    case 3u:
        enter_at(self, p1 ? 0xA8u : 0x98u, p1 ? 0xD8u : 0xC8u);
        return;
    default:
        if (!p1) sor2_w16(self + OBJ_ANIM, 0u);
        enter_at(self, p1 ? 0x50u : 0xF0u, 0xB8u);
        return;
    }
}
