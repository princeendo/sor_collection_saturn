/*
 * Enemies getting back to their feet after Stage 1 (M2.2c): state
 * handlers of kinds $16 (table $01A976), $1E ($01907E), $20 ($0199C0),
 * $24 ($011DB0) and $32 ($01F626) that the enemy dispatcher ($00DDE6)
 * reaches, each ending in state 2 (standing) or the next move. The
 * dispatcher reads no register a handler leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long: this frame's X move */
    OBJ_FLAGS_48 = 0x48u,  /* bit 7: holds a player */
    OBJ_FLAGS_49 = 0x49u,  /* bit 2 hit, 4 held, 5 holding, 6, 7 in play */
    OBJ_FREEZE = 0x4Au,    /* byte */
    OBJ_TIMER_50 = 0x50u,  /* word */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_TARGET = 0x8Au,    /* long: the player it deals with */
    OBJ_LAST_TARGET = 0xB0u, /* long */
    OBJ_GRIP = 0xC5u,      /* byte: counts down while holding */
    OBJ_MOVE = 0xCEu,      /* word: the next move */
    OBJ_COUNT = 0xD0u,     /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0 */
    HOLD_ANIMS = 0x01A7C2u, /* words by the held player's kind */
    PLAYER_HELD = 0x1Cu,   /* the held player's state */
};

static inline __attribute__((unused)) void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static inline __attribute__((unused)) void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static inline __attribute__((unused)) bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }
static inline __attribute__((unused)) void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/* Stand again: animation 0, state 2, +$CE and +$D0 cleared (the tails at
 * $01BBB4, $01A840 and $020796). */
static inline __attribute__((unused)) void stand(uint32_t self) {
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
}

/*
 * @routine $01A798
 *
 * Kind $20 (table $0199C0) grabbing the player +$8A. With +$48 bit 7
 * (it holds the player): state $12, +$4A cleared and the animation from
 * HOLD_ANIMS by the player's kind. Otherwise, while the player is held
 * (its +$49 bit 5): the hit reaction ($00541A; taken ends the frame);
 * with the player in state $1C, +$C5 counts down, and below 0 it throws
 * the player (its +$49 bit 5 cleared, height word -$10, X move word $10,
 * negated when it faces left) and leaps back itself (+$50 = $0A, +$49
 * bit 4 cleared, X speed $10000, Z speed -$8000, animation $32, state
 * $30). When the player is not held it stands: +$49 bit 7 set, bits 4
 * and 5 cleared.
 */
void sor2_kind32_grab_state(uint32_t self) {
    const uint32_t player = sor2_r32(self + OBJ_TARGET);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x12u);
        sor2_w8(self + OBJ_FREEZE, 0u);
        const uint32_t at = (uint32_t)((int32_t)HOLD_ANIMS + (int16_t)sor2_r16(player + OBJ_KIND));
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | sor2_be16(sor2_data(at, 2u))));
        return;
    }
    if ((sor2_r8(player + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_COUNT, 0u);
        or8(self + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_49, 0x10u);
        clear8(self + OBJ_FLAGS_49, 0x20u);
        set_anim(self, 0u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(player + OBJ_STATE) != PLAYER_HELD) return;
    const uint8_t grip = (uint8_t)(sor2_r8(self + OBJ_GRIP) - 1u);
    sor2_w8(self + OBJ_GRIP, grip);
    if ((grip & 0x80u) == 0u) return;
    sor2_w16(self + OBJ_TIMER_50, 0x0Au);
    clear8(self + OBJ_FLAGS_49, 0x10u);
    clear8(player + OBJ_FLAGS_49, 0x20u);
    sor2_w16(player + OBJ_HEIGHT, 0xFFF0u);
    sor2_w16(player + OBJ_MOVE_X, 0x0010u);
    if ((sor2_r8(player + OBJ_FACING) & 0x01u) != 0u) {
        sor2_w32(player + OBJ_MOVE_X, 0u - sor2_r32(player + OBJ_MOVE_X));
    }
    sor2_w32(self + OBJ_SPEED_X, 0x00010000u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFF8000u);
    set_anim(self, 0x32u);
    sor2_w16(self + OBJ_STATE, 0x30u);
}

/*
 * @routine $01BDA6
 *
 * Kind $16 (table $01A976; also kinds $34 and $36) recovering: the hit
 * and held reactions first ($00541A, $00552C; either taken ends the
 * frame); once the animation's last frame was shown (+$1E bit 0) it
 * stands (state 2).
 */
void sor2_kind22_recover_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (last_frame(self)) stand(self);
}

/*
 * @routine $0198BE
 *
 * Kind $1E (table $01907E) sliding back: +$49 bits 6 and 2 cleared; when
 * bit 2 was set (hit again) the X speed +$2A becomes $30000 and +$D0
 * gains $0A. +$40 takes the X speed (negated when it faces left), which
 * then slows by $7000 down to 0. +$D0 counts down; below 0 it stands:
 * +$48 bit 0 cleared, +$CE = 7, +$D0 = 0, animation 0, state 2.
 */
void sor2_kind30_slide_state(uint32_t self) {
    const uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(f & ~0x44u));
    if ((f & 0x04u) != 0u) {
        sor2_w32(self + OBJ_SPEED_X, 0x00030000u);
        sor2_w16(self + OBJ_COUNT, (uint16_t)(sor2_r16(self + OBJ_COUNT) + 0x0Au));
    }
    const uint32_t vx = sor2_r32(self + OBJ_SPEED_X);
    sor2_w32(self + OBJ_MOVE_X, vx);
    const uint32_t slower = vx - 0x7000u;
    sor2_w32(self + OBJ_SPEED_X, (slower & 0x80000000u) != 0u ? 0u : slower);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        sor2_w32(self + OBJ_MOVE_X, 0u - sor2_r32(self + OBJ_MOVE_X));
    }
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    if ((n & 0x8000u) == 0u) return;
    clear8(self + OBJ_FLAGS_48, 0x01u);
    sor2_w16(self + OBJ_MOVE, 7u);
    sor2_w16(self + OBJ_COUNT, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $01288A
 *
 * Kind $24 (table $011DB0) waiting for a player: with a target ($00F234)
 * no more than $90 away across it stands (state 2), +$DE bit 0 cleared
 * and +$49 bit 7 set.
 */
void sor2_kind36_wait_state(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    if (!t.found || t.dx > 0x90u) return;
    stand(self);
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    or8(self + OBJ_FLAGS_49, 0x80u);
}

/*
 * @routine $02076A
 *
 * Kind $32 (table $01F626) after a throw: the hit reaction ($00541A),
 * and from animation $12 up (unsigned) the held reaction ($00552C);
 * either taken ends the frame. Holding a player (+$48 bit 7), or held
 * (+$49 bit 4) at the animation's end: animation $0C, state $0C.
 * Otherwise at the animation's end (+$1E bit 0) it stands (state 2) and,
 * when its player +$8A is not the last one (+$B0), takes it as the last
 * one and starts state $28 (animation $3E).
 */
void sor2_kind50_after_throw_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(self + OBJ_ANIM) >= 0x12u && sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        if (!last_frame(self)) return;
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) {
            stand(self);
            const uint32_t player = sor2_r32(self + OBJ_TARGET);
            if (player == sor2_r32(self + OBJ_LAST_TARGET)) return;
            sor2_w32(self + OBJ_LAST_TARGET, player);
            sor2_w16(self + OBJ_STATE, 0x28u);
            set_anim(self, 0x3Eu);
            return;
        }
    }
    set_anim(self, 0x0Cu);
    sor2_w16(self + OBJ_STATE, 0x0Cu);
}
