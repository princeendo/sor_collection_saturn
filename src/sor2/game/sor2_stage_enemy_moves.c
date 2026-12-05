/*
 * An enemy's next move (M2.2b): the enemy handlers draw a move kind and
 * its timings from per-enemy odds and ranges at +$E0 to +$FB, and pick
 * the way to go from where their target player is ($00F234).
 */
#include "sor2_game.h"

enum {
    OBJ_MOVE = 0xCEu,       /* word: the move kind drawn */
    OBJ_MOVE_D0 = 0xD0u,    /* word: the move's timings and ways */
    OBJ_MOVE_D2 = 0xD2u,
    OBJ_MOVE_D4 = 0xD4u,
    OBJ_MOVE_D6 = 0xD6u,
    OBJ_ODDS = 0xE0u,       /* five bytes: each move kind's odds in 100 */
    OBJ_DIR_BASE = 0xF3u,   /* byte: the base of $00F5B2's distance */
    NEAR_X = 0x10u,         /* |dX| up to this: straight up or down */
    NEAR_Y = 0x02u,         /* |dY| up to this: straight across */
    ENEMIES = 0xFFFFF100u,
    WAYS = 0x00F5A2u,       /* $00F520's ways, two a direction */
};

/* A byte from n + 0 to n + (the byte at `range`) - 1: the byte at `base`
 * plus a random number below the byte at `range` ($00F686), as a word
 * (the original's ADD.B on a result below $100, so the high byte is 0). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/*
 * @routine $00F130
 *
 * Move kind 1 for `self` (A2): +$CE = 1, +$D6 drawn from +$EA and +$EB,
 * +$D2 a random number below 8 ($00F6A0), +$D0 drawn from +$E8 and +$E9
 * (draw: the base byte plus a random number below the range byte). It
 * clears C; its callers (enemy handlers from $01AFC0 on, and $00F0E0)
 * read no register or flag it leaves.
 */
void sor2_enemy_move1(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 1u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xEBu, 0xEAu));
    sor2_w16(self + OBJ_MOVE_D2, sor2_random_below(8u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xE9u, 0xE8u));
}

/*
 * @routine $00F1E8
 *
 * Move kind 5 for `self` (A2): +$CE = 5, +$D6 drawn from +$FA and +$FB,
 * +$D0 from +$F8 and +$F9. It clears C (the tail $00F114 it shares with
 * $00F0E0); its callers read no register or flag it leaves.
 */
void sor2_enemy_move5(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 5u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xFBu, 0xFAu));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF9u, 0xF8u));
}

/*
 * @routine $00F0E0
 *
 * Draw `self`'s (A2) next move: a random number below 100 ($00F6A0) is
 * set against the odds +$E0 to +$E4 in turn (each subtracted as a byte;
 * the first that borrows is the kind, 0 to 4). Kind 0: +$CE = 0, +$D0
 * drawn from +$E6 and +$E7. Kind 1: $00F130, which it jumps to. Kind 2:
 * +$CE = 2, +$D6 drawn from +$ED and +$EE, +$D0 = +$EC. Kind 3: +$CE = 3,
 * +$D0 drawn from +$F1 and +$F2, +$D4 from +$EF and +$F0, +$D6 = +$F3.
 * Kind 4: +$CE = 4, +$D6 drawn from +$F6 and +$F7, +$D4 a random number
 * below 2, +$D0 drawn from +$F4 and +$F5. With none, true (the original's
 * C set) and nothing changes but the random state. Its callers (enemy
 * handlers from $012262 on) read C and no other flag or register it
 * leaves (A0, D3 it keeps).
 */
bool sor2_enemy_choose_move(uint32_t self) {
    uint8_t left = (uint8_t)sor2_random_below(100u);
    unsigned kind = 0u;
    for (; kind < 5u; kind++) {
        const uint8_t odds = sor2_r8(self + OBJ_ODDS + kind);
        if (left < odds) break;
        left = (uint8_t)(left - odds);
    }
    switch (kind) {
    case 0u:
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xE7u, 0xE6u));
        return false;
    case 1u:
        sor2_enemy_move1(self);
        return false;
    case 2u:
        sor2_w16(self + OBJ_MOVE, 2u);
        sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xEEu, 0xEDu));
        sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + 0xECu));
        return false;
    case 3u:
        sor2_w16(self + OBJ_MOVE, 3u);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF2u, 0xF1u));
        sor2_w16(self + OBJ_MOVE_D4, draw(self, 0xF0u, 0xEFu));
        sor2_w16(self + OBJ_MOVE_D6, sor2_r8(self + OBJ_DIR_BASE));
        return false;
    case 4u:
        sor2_w16(self + OBJ_MOVE, 4u);
        sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xF7u, 0xF6u));
        sor2_w16(self + OBJ_MOVE_D4, sor2_random_below(2u));
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF5u, 0xF4u));
        return false;
    default:
        return true;
    }
}

/*
 * @routine $00F496
 *
 * One of eight ways (D0, 0-7) for `self` (A2) to go toward its target
 * ($00F234). No target: 4. Within 2 in depth (|dY|, unsigned): 2 (the
 * target not to the left, bit 0 of the bits) or 6. Otherwise, with the
 * target not above (bit 1): within $10 across (|dX|) 4, else 3 or 5 (not
 * to the left or to the left); above: within $10 0, else 1 or 7. It
 * restores D1-D3 and A0 and always clears C; its callers (enemy handlers
 * from $012118 on) read D0 (their BCS after it is never taken).
 */
uint16_t sor2_enemy_way8(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found) return 4u;
    const bool right = (t.dirs & 1u) != 0u;
    if (t.dy <= NEAR_Y) return right ? 2u : 6u;
    if ((t.dirs & 2u) != 0u) {
        if (t.dx <= NEAR_X) return 4u;
        return right ? 3u : 5u;
    }
    if (t.dx <= NEAR_X) return 0u;
    return right ? 1u : 7u;
}

/*
 * @routine $00F520
 *
 * As $00F496 with sixteen entries, two a way (0, 2, ... $0E; no target:
 * 0; within 2 in depth: 4 or $0C; not above: within $10 8, else 6 or $0A;
 * above: within $10 0, else 2 or $0E), plus bit 0 of `pick` (the caller's
 * D0.B), looked up in the bytes at $00F5A2. It restores D1-D4 and A0 and
 * always clears C; its callers (enemy handlers from $0120F2 on) read D0
 * (the byte, zero-extended).
 */
uint16_t sor2_enemy_way16(uint32_t self, uint8_t pick) {
    const sor2_target_t t = sor2_pick_target(self);
    uint16_t at;
    const bool right = (t.dirs & 1u) != 0u;
    if (!t.found) {
        at = 0u;
    } else if (t.dy <= NEAR_Y) {
        at = right ? 4u : 0x0Cu;
    } else if ((t.dirs & 2u) != 0u) {
        at = t.dx <= NEAR_X ? 8u : (right ? 6u : 0x0Au);
    } else {
        at = t.dx <= NEAR_X ? 0u : (right ? 2u : 0x0Eu);
    }
    return *sor2_data(WAYS + at + (pick & 1u), 1u);
}

/*
 * @routine $00F5B2
 *
 * How `self` (A2) stands off its target ($00F234): its slot's distance
 * d = ((self - $FFF100) >> 5) - $14 + `base` (the caller's D0.W; 16-bit),
 * and +$D6 = +$F3. No target: none (the original's C set; D0 is then
 * what $00F234 left, which the callers do not read). Otherwise, with |dX| + |dY| = dist: +$D6 = 6 when |dist - d| is
 * at most 3 (16-bit); then D0 = -1 when dist is d, 2 or 6 when it is
 * nearer (6 with the target not to the left) and 6 or 2 when farther.
 * It restores D1-D4 and A0; its callers (enemy handlers from $0120B0 on)
 * read C and, when it is clear, D0.W (TST.W, BMI).
 */
sor2_stand_off_t sor2_enemy_stand_off(uint32_t self, uint16_t base) {
    const uint16_t d = (uint16_t)((uint16_t)((uint16_t)(self - ENEMIES) >> 5) - 0x14u + base);
    const uint16_t f3 = sor2_r8(self + OBJ_DIR_BASE);
    sor2_w16(self + OBJ_MOVE_D6, f3);
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found) return (sor2_stand_off_t){false, 0u};
    uint16_t gap = (uint16_t)(t.dist - d);
    if ((gap & 0x8000u) != 0u) gap = (uint16_t)-gap;
    if (gap <= 3u) sor2_w16(self + OBJ_MOVE_D6, 6u);
    if (t.dist == d) return (sor2_stand_off_t){true, 0xFFFFu};
    const bool right = (t.dirs & 1u) != 0u;
    if (t.dist < d) return (sor2_stand_off_t){true, right ? 6u : 2u};
    return (sor2_stand_off_t){true, right ? 2u : 6u};
}
