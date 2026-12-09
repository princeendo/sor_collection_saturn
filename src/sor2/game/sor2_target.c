/*
 * Enemies choosing the player they go for (M2.2b).
 */
#include "sor2_game.h"

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    OBJ_STATE = 0x00u,     /* word: 0 not in play; $32 and up not in play */
    OBJ_ANIM = 0x0Eu,      /* bit 0 the facing */
    OBJ_X = 0x20u,         /* the shadow position */
    OBJ_Y = 0x24u,
    OBJ_FLAGS_49 = 0x49u,  /* bit 7: a candidate (strict rules) */
    OBJ_TARGET = 0xD8u,    /* long: the player kept */
    OBJ_RECHECK = 0xDCu,   /* word: count down to choosing again */
    IN_PLAY_LIMIT = 0x32u,
    RECHECK = 0x1Eu,
};

/* $00E610 / $00E624: the player's state word is nonzero and below $32. */
static bool in_play(uint32_t player) {
    const uint16_t state = sor2_r16(player + OBJ_STATE);
    return state != 0u && state < IN_PLAY_LIMIT;
}

/* |a - b| (16 bits); clears `bit` of *dirs when a - b is negative. */
static uint16_t distance(uint16_t a, uint16_t b, uint8_t *dirs, uint8_t bit) {
    uint16_t d = (uint16_t)(a - b);
    if ((d & 0x8000u) != 0u) {
        d = (uint16_t)(0u - d);
        *dirs &= (uint8_t)~bit;
    }
    return d;
}

static sor2_target_t nearest_player(uint32_t self, bool strict) {
    sor2_target_t r = {false, 0u, 0u, 0u, 0u, 0u};
    uint8_t dirs = 0x0Fu;
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_RECHECK) - 1u);
    sor2_w16(self + OBJ_RECHECK, count);
    bool keep = false;
    if ((count & 0x8000u) == 0u) {
        r.target = sor2_r32(self + OBJ_TARGET);
        const uint16_t state = sor2_r16(r.target + OBJ_STATE);
        keep = state != 0u && state < IN_PLAY_LIMIT &&
               !(strict && (state == 0x0Au || state == 0x06u || state == 0x08u));
    }
    if (keep) {
        r.dx = distance(sor2_r16(r.target + OBJ_X), sor2_r16(self + OBJ_X), &dirs, 0x01u);
        r.dy = distance(sor2_r16(r.target + OBJ_Y), sor2_r16(self + OBJ_Y), &dirs, 0x02u);
        r.dist = (uint16_t)(r.dx + r.dy);
    } else {
        const bool p1 = (!strict || (sor2_r8(PLAYER1 + OBJ_FLAGS_49) & 0x80u) != 0u) && in_play(PLAYER1);
        const bool p2 = (!strict || (sor2_r8(PLAYER2 + OBJ_FLAGS_49) & 0x80u) != 0u) && in_play(PLAYER2);
        if (!p1 && !p2) {
            sor2_w16(self + OBJ_RECHECK, 0u);
            return r;
        }
        /* A player not in play counts as $FFFF away; on a tie the first. */
        uint16_t dx1 = 0u, dy1 = 0u, sum1 = 0xFFFFu, dx2 = 0u, dy2 = 0u, sum2 = 0xFFFFu;
        if (p1) {
            dx1 = distance(sor2_r16(PLAYER1 + OBJ_X), sor2_r16(self + OBJ_X), &dirs, 0x01u);
            dy1 = distance(sor2_r16(PLAYER1 + OBJ_Y), sor2_r16(self + OBJ_Y), &dirs, 0x02u);
            sum1 = (uint16_t)(dx1 + dy1);
        }
        if (p2) {
            dx2 = distance(sor2_r16(PLAYER2 + OBJ_X), sor2_r16(self + OBJ_X), &dirs, 0x04u);
            dy2 = distance(sor2_r16(PLAYER2 + OBJ_Y), sor2_r16(self + OBJ_Y), &dirs, 0x08u);
            sum2 = (uint16_t)(dx2 + dy2);
        }
        if (sum1 <= sum2) {
            r.target = PLAYER1;
            r.dist = sum1;
            r.dx = dx1;
            r.dy = dy1;
        } else {
            r.target = PLAYER2;
            r.dist = sum2;
            r.dx = dx2;
            r.dy = dy2;
            dirs = (uint8_t)(dirs >> 2);
        }
        sor2_w32(self + OBJ_TARGET, r.target);
        sor2_w16(self + OBJ_RECHECK, RECHECK);
    }
    dirs &= 0x03u;
    dirs |= (uint8_t)(((sor2_r16(r.target + OBJ_ANIM) ^ sor2_r16(self + OBJ_ANIM)) & 1u) << 2);
    r.found = true;
    r.dirs = dirs;
    return r;
}

/*
 * @routine $00F234
 *
 * The player the enemy `self` (A2) goes for. It keeps its target (+$D8)
 * while the count +$DC, decremented each call, is not negative and the
 * target is in play (state word nonzero, below $32). Otherwise it picks the
 * nearer player in play by |dX| + |dY| of the shadow positions (+$20,
 * +$24; the first on a tie), stores it and sets the count to $1E. With no
 * player in play the count is cleared and none is returned (the original's
 * C set). Returned as its callers read them: the target (A0), |dX| + |dY|
 * (D0.W), |dX| (D2.W), |dY| (D3.W), and bits (D1): 0 the target is not to
 * the left, 1 not above, 2 the two face different ways. (A chosen first
 * player when the second is $FFFF away and the first not in play cannot
 * occur: the original would leave the caller's D4/D5 in D2/D3.)
 */
sor2_target_t sor2_pick_target(uint32_t self) { return nearest_player(self, false); }

/* $00F234 and $00F342 leave |dY| in D3.W, or MOVEQ #-1 ($00F2C8) with no player in play. */
uint8_t sor2_target_d3(sor2_target_t t) { return t.found ? (uint8_t)t.dy : 0xFFu; }

/*
 * @routine $00F342
 *
 * As $00F234, but a kept target in state $0A, $06 or $08 is dropped, and a
 * player is a candidate only with bit 7 of its +$49 set.
 */
sor2_target_t sor2_pick_target_strict(uint32_t self) { return nearest_player(self, true); }
