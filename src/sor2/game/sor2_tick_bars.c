/*
 * The players' life bars move toward their life, and each player's view
 * of the enemy it fights: the enemy's name, face, life bar and lives in
 * the player's half of the status bar (M2.2b). Writes go through
 * sor2_vdp_* in the original's order and sizes; the original masks
 * interrupts around the clearing (MOVE SR / ORI #$0700,SR), left out.
 */
#include "sor2_game.h"

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word: the object kind, a word offset */
    OBJ_FLAGS = 0x1Eu,     /* bit 6: the enemy's bar is shown */
    OBJ_HOLD = 0x49u,      /* bits 4, 5: held, holding */
    OBJ_HUD_CMD = 0x74u,   /* long: VDP write command of the object's HUD */
    OBJ_LIFE = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,     /* word */
    OBJ_FACE = 0x84u,      /* word: the face's first tile */
    OBJ_HOLDING = 0x86u,   /* long: the object a player holds */
    OBJ_HELD_BY = 0x8Au,   /* long: the object holding the player */
    OBJ_BAR_TIME = 0x9Au,  /* byte: frames the enemy's bar stays up */
    OBJ_ENEMY_INFO = 0xA0u, /* long: the shown enemy's kind record */
    OBJ_BAR_UP = 0xA7u,    /* byte: nonzero while the enemy's bar is up */
    OBJ_SHOWN = 0xA8u,     /* word: the life the bar shows */
    OBJ_BAR_ENEMY = 0xAAu, /* long: the enemy whose bar is up */
    FONT_BASE = 0xFFFFFC12u, /* word: the HUD's tile base */
    KIND_RECORDS = 0x006D22u, /* longs, per kind / 2 */
    LIVES_MARKS = 0x001EA6u,  /* four bytes per lives count */
    BAR_TIME = 0xB4u,
    TILE_NONE = 0x0780u,
    PLAYER_BAR_TILES = 0x87D187D9u,
    ENEMY_BAR_TILES = 0x87D187DAu,
};

/*
 * @routine $0077D4
 *
 * Move the shown life +$A8 of the player `self` (A2) one step toward its
 * life +$80 (+2 up, -1 down, a signed compare) and redraw its bar ($001D3E,
 * the bar part of $001CE8, which the original jumps to) with the tiles
 * $87D187D9, unless +$00 is $36 or more. Returns the D3.B it leaves: the
 * caller's `d3` when +$00 is $36 or more, else $D9 (the bar's palette bits
 * go to D3's words, not its low byte). The callers ($005DF4, $00767A and
 * others) pass D3 on to the next player's state dispatcher ($00B4CC,
 * $00B44E), whose handlers take its low byte for the hit test; they read
 * no other register it leaves (its D2.W, the life).
 */
uint8_t sor2_life_step(uint32_t self, uint8_t d3) {
    if (sor2_r16(self + OBJ_STATE) >= 0x36u) return d3;
    const uint16_t life = sor2_r16(self + OBJ_LIFE);
    const uint16_t shown = sor2_r16(self + OBJ_SHOWN);
    if (life != shown) {
        sor2_w16(self + OBJ_SHOWN, (int16_t)life < (int16_t)shown ? (uint16_t)(shown - 1u) : (uint16_t)(shown + 2u));
        sor2_draw_bar(self, PLAYER_BAR_TILES);
    }
    return (uint8_t)PLAYER_BAR_TILES;
}

/* $001E2E: put up the bar of `enemy` in the player's half: the enemy's HUD
 * command `cmd` and face tile `tile`, its kind record, its panel ($001CE8,
 * tiles $87D187DA, the end cap + 4 when its +$82 is not 0), and its lives
 * marks (four bytes from $001EA6 + +$82 * 4) at +$74 + $00100000. It
 * leaves A6 = the kind record and D3.B = $DA ($001D3E keeps $87DA's low
 * byte). */
static void put_up(uint32_t player, uint32_t enemy, uint32_t cmd, uint16_t tile, sor2_left_t *left) {
    sor2_w8(player + OBJ_BAR_UP, 0xFFu);
    sor2_w32(enemy + OBJ_HUD_CMD, cmd);
    sor2_w16(enemy + OBJ_FACE, tile);
    const uint16_t kind = (uint16_t)(sor2_r16(enemy + OBJ_KIND) * 2u);
    left->a6 = sor2_be32(sor2_data((uint32_t)((int32_t)KIND_RECORDS + (int16_t)kind), 4u));
    left->d3 = (uint8_t)ENEMY_BAR_TILES;
    sor2_w32(player + OBJ_ENEMY_INFO, left->a6);
    sor2_w32(player + OBJ_BAR_ENEMY, enemy);
    sor2_w8(player + OBJ_FLAGS, (uint8_t)(sor2_r8(player + OBJ_FLAGS) | 0x40u));
    uint32_t tiles = ENEMY_BAR_TILES;
    if (sor2_r16(enemy + OBJ_LIVES) != 0u) tiles += 0x00040000u;
    sor2_draw_panel(enemy, tiles);
    left->d2 = (left->d2 & 0xFFFF0000u) | TILE_NONE; /* $001D98, the panel's last D2.W */
    const uint16_t at = (uint16_t)(sor2_r16(enemy + OBJ_LIVES) << 2);
    const uint8_t *marks = sor2_data((uint32_t)((int32_t)LIVES_MARKS + (int16_t)at), 4u);
    sor2_vdp_ctrl32(sor2_r32(enemy + OBJ_HUD_CMD) + 0x00100000u);
    for (unsigned i = 0; i < 4u; i++) sor2_vdp_data((uint16_t)(marks[i] + sor2_r16(FONT_BASE)));
    sor2_w8(player + OBJ_BAR_TIME, BAR_TIME);
}

/* $001E24: take the enemy's bar down when one is up: the shown enemy's
 * +$74 becomes `cmd`, and $0780 over 17 cells at +$74 - $00060000 and 17
 * at +$74 + $007A0000. Its loops leave D7.W = $FFFF. */
static void take_down(uint32_t player, uint32_t cmd, sor2_left_t *left) {
    if (sor2_r8(player + OBJ_BAR_UP) == 0u) return;
    left->d7 = 0xFFFFu;
    const uint32_t enemy = sor2_r32(player + OBJ_BAR_ENEMY);
    sor2_w32(enemy + OBJ_HUD_CMD, cmd);
    sor2_w8(player + OBJ_BAR_UP, 0u);
    sor2_w32(player + OBJ_BAR_ENEMY, 0u);
    sor2_vdp_ctrl32(sor2_r32(enemy + OBJ_HUD_CMD) - 0x00060000u);
    for (unsigned i = 0; i < 17u; i++) sor2_vdp_data(TILE_NONE);
    sor2_vdp_ctrl32(sor2_r32(enemy + OBJ_HUD_CMD) + 0x007A0000u);
    for (unsigned i = 0; i < 17u; i++) sor2_vdp_data(TILE_NONE);
}

/*
 * @routine $001DCC
 *
 * The enemy bar of the player `player` (A3), at the VDP command `cmd` (D1)
 * with the face tile `tile` (D2.W), unless +$00 is $34 or more. The enemy
 * is the object it holds (+$86), else the one holding it (+$8A); none:
 * nothing. An enemy at or below $FFFFF000 (unsigned) takes the bar down;
 * one no longer in use (+$00 zero) clears +$86 and +$8A and takes it
 * down. A new enemy (+$AA), a change in its life (+$80 against +$A8), or
 * no bar up yet (+$A7 zero, unless held or holding) puts it up. While
 * held or holding (+$49 bits 4, 5) the bar's time +$9A is $B4, else it
 * counts down; at 0, +$86 and +$8A are cleared and the bar taken down.
 * It leaves A6 and D3.B when it puts the bar up, D7.W when it takes it
 * down (`left`); $001DAE passes them on.
 */
static void enemy_bar(uint32_t player, uint32_t cmd, uint16_t tile, sor2_left_t *left) {
    if (sor2_r16(player + OBJ_STATE) >= 0x34u) return;
    uint32_t enemy = sor2_r32(player + OBJ_HOLDING);
    if (enemy == 0u) enemy = sor2_r32(player + OBJ_HELD_BY);
    if (enemy == 0u) return;
    if (enemy <= 0xFFFFF000u) {
        take_down(player, cmd, left);
        return;
    }
    if (sor2_r16(enemy + OBJ_STATE) != 0u) {
        if (enemy != sor2_r32(player + OBJ_BAR_ENEMY) || sor2_r16(enemy + OBJ_LIFE) != sor2_r16(enemy + OBJ_SHOWN)) {
            put_up(player, enemy, cmd, tile, left);
            return;
        }
        if ((sor2_r8(player + OBJ_HOLD) & 0x30u) != 0u) {
            sor2_w8(player + OBJ_BAR_TIME, BAR_TIME);
            return;
        }
        if (sor2_r8(player + OBJ_BAR_UP) == 0u) {
            put_up(player, enemy, cmd, tile, left);
            return;
        }
        const uint8_t time = (uint8_t)(sor2_r8(player + OBJ_BAR_TIME) - 1u);
        sor2_w8(player + OBJ_BAR_TIME, time);
        if (time != 0u) return;
    }
    sor2_w32(player + OBJ_HOLDING, 0u);
    sor2_w32(player + OBJ_HELD_BY, 0u);
    take_down(player, cmd, left);
}

void sor2_enemy_bar(uint32_t player, uint32_t cmd, uint16_t tile) {
    sor2_left_t left = {0u, 0u, 0u, 0u, 0u, 0u};
    enemy_bar(player, cmd, tile, &left);
}

/*
 * @routine $001DAE
 *
 * The enemy bars of both players ($001DCC): player 1 at $51880003 with
 * the face tile $87F8, player 2 (which the original falls into) at
 * $51B20003 with $87FC. It returns the A6, D3.B and D7.W they leave
 * (`in` for the rest), which the stage frame's area flow reads, and D2.W:
 * the face tile ($87F8, then $87FC), or $0780 after a panel is drawn
 * ($001CE8 ends with it); its other callers ($005E10 and others) read
 * none of them.
 */
sor2_left_t sor2_enemy_bars(sor2_left_t in) {
    in.d2 = (in.d2 & 0xFFFF0000u) | 0x87F8u;
    enemy_bar(PLAYER1, 0x51880003u, 0x87F8u, &in);
    in.d2 = (in.d2 & 0xFFFF0000u) | 0x87FCu;
    enemy_bar(PLAYER2, 0x51B20003u, 0x87FCu, &in);
    return in;
}
