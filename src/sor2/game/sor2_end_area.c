/*
 * The end of an area (M2.2b): a player with no health left loses a life
 * and enters again, the players' health topped up for the next area, the
 * screen faded out and the objects cleared; and a player's panel blanked
 * when it is out of the game. The handlers here are slots of the area
 * dispatcher $0081FA's tables.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_HUD_CMD = 0x74u,    /* long: VDP write command of the player's HUD */
    OBJ_HEALTH = 0x80u,     /* word: $68 full */
    OBJ_LIVES = 0x82u,      /* word: below 0, out of the game */
    OBJ_CONTINUES = 0xA4u,  /* word */
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    ENTERING = 0xFFFFFC4Du, /* byte: $FF while a player enters again */
    HEALTH_STEP = 8u,
    HEALTH_FULL = 0x68u,
    BLANK_TILE = 0x0780u,
    OBJECTS = 0xFFFFF100u,  /* the objects cleared at the end: $2C0 longs */
    OBJECTS_LONGS = 0x2C0u,
    SCRIPT = 0xFFFFFA40u,   /* the stage script's state */
    SOUND_END = 0x0001u,
};

/*
 * @routine $0080B0
 *
 * Blank the panel of the player `self` (A2): with interrupts masked (MOVE
 * SR, ORI #$0700; left out here), four rows from the VDP write command
 * +$74 - $00060000, a row down ($00800000) each, of 17 words $0780 (DBF
 * from $10). Its callers ($0082B2, which jumps here as the end of $0082A2,
 * and $00BA0C) read none of the registers it leaves (D0, D1, D6, D7, A1).
 */
void sor2_panel_blank(uint32_t self) {
    uint32_t cmd = sor2_r32(self + OBJ_HUD_CMD) - 0x00060000u;
    for (unsigned r = 0; r < 4u; r++) {
        sor2_vdp_ctrl32(cmd);
        for (unsigned i = 0; i < 17u; i++) sor2_vdp_data(BLANK_TILE);
        cmd += 0x00800000u;
    }
}

/*
 * @routine $0083E8
 *
 * The player `self` (A2) at an area's end. Health +$80 above 0 (signed):
 * SOR2_LIFE_KEPT (the original's C clear). Otherwise a life used (+$82
 * down by 1): when lives are left (not below 0), $FFFC4D = $FF and the
 * player enters again ($007E9C), SOR2_LIFE_USED; when none are, its
 * continues +$A4 down by 1 and the game over ($00B988),
 * SOR2_LIFE_GAME_OVER. Both are C set.
 * Its callers read C ($0084CA, $0084EC, $0083A8, $0083CC) or nothing
 * ($008988, $008996); after $007E9C, D6.W is $0780 and D7.W $FFFF (its
 * blank rows), which $008510 passes on to $008812.
 */
sor2_life_t sor2_end_life(uint32_t self) {
    if ((int16_t)sor2_r16(self + OBJ_HEALTH) > 0) return SOR2_LIFE_KEPT;
    const uint16_t lives = (uint16_t)(sor2_r16(self + OBJ_LIVES) - 1u);
    sor2_w16(self + OBJ_LIVES, lives);
    if ((lives & 0x8000u) == 0u) {
        sor2_w8(ENTERING, 0xFFu);
        sor2_player_enter(self);
        return SOR2_LIFE_USED;
    }
    sor2_w16(self + OBJ_CONTINUES, (uint16_t)(sor2_r16(self + OBJ_CONTINUES) - 1u));
    sor2_game_over(self);
    return SOR2_LIFE_GAME_OVER;
}

/* One player at the area's end: in the game (+$82 not below 0) and with
 * its health kept ($0083E8, C clear), +$80 up by 8 to at most $68 (an
 * unsigned compare). True when $0083E8 had it enter again. */
static bool top_up(uint32_t self) {
    if ((int16_t)sor2_r16(self + OBJ_LIVES) < 0) return false;
    const sor2_life_t life = sor2_end_life(self);
    if (life != SOR2_LIFE_KEPT) return life == SOR2_LIFE_USED;
    uint16_t health = (uint16_t)(sor2_r16(self + OBJ_HEALTH) + HEALTH_STEP);
    sor2_w16(self + OBJ_HEALTH, health);
    if (health > HEALTH_FULL) sor2_w16(self + OBJ_HEALTH, HEALTH_FULL);
    return false;
}

/*
 * @routine $0084C0
 *
 * Both players at the area's end (player 1 $FFEF00, then player 2
 * $FFF000): one in the game whose health is kept gets 8 more, to at most
 * $68; one with none left uses a life ($0083E8). Returns true when either
 * entered again ($007E9C), which leaves D6.W = $0780 and D7.W = $FFFF;
 * its callers ($008510 and $00845C, then $008812) read those alone.
 */
bool sor2_end_health(void) {
    const bool p1 = top_up(PLAYER1);
    const bool p2 = top_up(PLAYER2);
    return p1 || p2;
}

/*
 * The shared ending from $008512: the screen faded out ($008812, with the
 * D6, D7 and A6 it gets), $FFF100-$FFFBFF cleared, and the stage script's
 * state at $FFFA40 set: +$0A = $05A0, +$0C = $009C, +$0E = 0, +$10 =
 * $FFFF, +$02 = $0100, +$06 = $0050, +$1E (a byte) = 0.
 */
static uint32_t fade_and_clear(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    d2 = sor2_screen_fade_out(d6, d7, a6, d2);
    for (uint32_t i = 0; i < OBJECTS_LONGS; i++) sor2_w32(OBJECTS + 4u * i, 0u);
    sor2_w16(SCRIPT + 0x0Au, 0x05A0u);
    sor2_w16(SCRIPT + 0x0Cu, 0x009Cu);
    sor2_w16(SCRIPT + 0x0Eu, 0u);
    sor2_w16(SCRIPT + 0x10u, 0xFFFFu);
    sor2_w16(SCRIPT + 0x02u, 0x0100u);
    sor2_w16(SCRIPT + 0x06u, 0x0050u);
    sor2_w8(SCRIPT + 0x1Eu, 0u);
    return d2;
}

/*
 * @routine $008510
 *
 * An area's end (a slot of the dispatcher $0081FA's tables): the players'
 * health ($0084C0), then the screen faded out and the objects cleared
 * (the original falls into $008512). `d6`, `d7` and `a6` are the
 * dispatcher's D6.W, D7.W and A6, which $008812 keeps; after a player
 * entered again they are $0780 and $FFFF. It returns the D2 it leaves
 * (`d2`, the dispatcher's, as the fade's frame waits leave it; $0084C0
 * writes no D2), which the next area's set-up reads ($00910C); the
 * dispatcher reads no other register it leaves.
 */
uint32_t sor2_end_fade(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    if (sor2_end_health()) {
        d6 = BLANK_TILE;
        d7 = 0xFFFFu;
    }
    return fade_and_clear(d6, d7, a6, d2);
}

/*
 * @routine $008506
 *
 * As $008510 (which it falls into), after the sound request 1 (D1 = 0).
 */
uint32_t sor2_end_fade_sound(uint16_t d6, uint16_t d7, uint32_t a6, uint32_t d2) {
    sor2_sound_request(SOUND_END);
    return sor2_end_fade(d6, d7, a6, d2);
}
