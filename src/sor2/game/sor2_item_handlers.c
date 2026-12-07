/*
 * The item objects' state handlers (M2.2b): the six objects at $FFF700
 * that hold items, weapons and other stage objects, run by the item pass
 * $010AF0 through its tables (sor2_item_pass.c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_X = 0x02u,         /* long: screen position */
    OBJ_Y = 0x06u,         /* long */
    OBJ_TILE = 0x0Au,      /* word: sprite tile attributes */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_LINK = 0x10u,      /* word */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 4 flickers */
    OBJ_SLOT = 0x1Fu,      /* byte: the first slot of its chain at $FFFA00 */
    OBJ_SHADOW_X = 0x20u,  /* long; its high word the X */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* byte */
    OBJ_DROP = 0x33u,      /* byte: what it leaves when it goes ($FF none) */
    OBJ_COUNT_3A = 0x3Au,  /* word */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_MOVE_Y = 0x44u,    /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_FREEZE = 0x4Au,    /* byte: set by $004B92 on a hit */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height above the shadow (negative up) */
    OBJ_FROM_X = 0x62u,    /* long */
    OBJ_TIMER_72 = 0x72u,  /* word */
    FRAME = 0xFFFFFC11u,   /* byte; bit 0 alternates by frame */
    CAMERA_X = 0xFFFFFC22u, /* word */
    PLAYER1_STATE = 0xFFFFEF00u,
    PLAYER2_STATE = 0xFFFFF000u,
    SLOTS = 0xFFFFFA00u,   /* the $20-byte slots of the sprite chains */
    PIECE_SPEEDS = 0xFFFFA900u, /* seven X and Y speeds (longs) of the pieces */
    DROPS = 0x1F0CEEu,     /* $12-byte records of what an object leaves */
    GRAVITY = 0x4000u,
    SOUND_WALL = 0x042Au,
};

/* Bit 4 of +$1E flips when bit 0 of $FFFC11 is clear: the object flickers. */
static void flicker(uint32_t obj) {
    if ((sor2_r8(FRAME) & 0x01u) == 0u) sor2_w8(obj + OBJ_VISIBLE, (uint8_t)(sor2_r8(obj + OBJ_VISIBLE) ^ 0x10u));
}

/* State 0, +$49 and +$1E cleared: the object leaves play. */
static void leave_play(uint32_t self) {
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_VISIBLE, 0u);
}

/* The facing bit of +$0E kept, the rest $16 (lying). */
static void anim_lying(uint32_t self) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | 0x16u));
}

/*
 * @routine $010C06
 *
 * The handler of the states with nothing to do: a bare RTS that the item
 * tables name. Its caller $010AF0 reads no register.
 */
void sor2_item_idle(uint32_t self) { (void)self; }

/*
 * @routine $010C08
 *
 * An object of kinds $8C-$94 in any state: when its shadow X +$20 plus
 * the camera $FFFC22 is left of -$10 (signed words) it leaves play
 * (+$00, +$49, +$1E cleared). Its caller $010AF0 reads no register.
 */
void sor2_item_scroll_off(uint32_t self) {
    const uint16_t x = (uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_SHADOW_X));
    if ((int16_t)x < -0x10) leave_play(self);
}

/*
 * @routine $010D0C
 *
 * An object knocked off the ground (state 4 after $010C28): it flickers;
 * +$72 counts down. While it lasts, +$40 = its X speed +$2A, its height
 * +$5E rises by its Z speed +$2E, which gravity ($4000) pulls; when it
 * lands (height not negative) it bounces: both speeds halved (signed),
 * the Z speed reversed and the height 0. Then $00EDDC moves it.
 * When +$72 runs out it goes back to +$62's X and leaves play; kind $8A
 * first calls $018C54 (state $0A, +$D2 3). With +$33 not negative, it
 * becomes that drop ($00E45E). With +$33 = $FF it is gone; else, with
 * both players' states nonzero and below $32, +$33 loses bit 7 and it
 * becomes that drop. Its caller $010AF0 reads no register.
 */
void sor2_item_knocked_off(uint32_t self) {
    flicker(self);
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_72) - 1u);
    sor2_w16(self + OBJ_TIMER_72, timer);
    if ((timer & 0x8000u) == 0u) {
        sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
        sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
        if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_SPEED_Z, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_Z) >> 1));
            sor2_w32(self + OBJ_SPEED_X, (uint32_t)((int32_t)sor2_r32(self + OBJ_SPEED_X) >> 1));
            sor2_w32(self + OBJ_SPEED_Z, 0u - sor2_r32(self + OBJ_SPEED_Z));
            sor2_w32(self + OBJ_HEIGHT, 0u);
        }
        (void)sor2_move_in_area(self);
        return;
    }
    sor2_w32(self + OBJ_SHADOW_X, sor2_r32(self + OBJ_FROM_X));
    if (sor2_r16(self + OBJ_KIND) == 0x8Au) sor2_spawn_parts(self, 0u, 0u, 0x000Au, 3u);
    leave_play(self);
    const uint8_t drop = sor2_r8(self + OBJ_DROP);
    if ((drop & 0x80u) == 0u) {
        sor2_object_from_record(self);
        return;
    }
    if (drop == 0xFFu) return;
    const uint16_t p1 = sor2_r16(PLAYER1_STATE);
    if (p1 == 0u || p1 >= 0x32u) return;
    const uint16_t p2 = sor2_r16(PLAYER2_STATE);
    if (p2 == 0u || p2 >= 0x32u) return;
    sor2_w8(self + OBJ_DROP, (uint8_t)(drop & 0x7Fu));
    sor2_object_from_record(self);
}

/*
 * @routine $010DFE
 *
 * An object lying before it goes: animation $16 with its facing bit;
 * +$72 counts down and when it runs out the object leaves play, else it
 * flickers. Its caller $010AF0 reads no register.
 */
void sor2_item_fade_away(uint32_t self) {
    anim_lying(self);
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_72) - 1u);
    sor2_w16(self + OBJ_TIMER_72, timer);
    if ((timer & 0x8000u) != 0u) {
        leave_play(self);
        return;
    }
    flicker(self);
}

/*
 * @routine $010E2E
 *
 * An object falling (state 4 of kinds $3C-$48): +$40 gains its X speed
 * +$2A, its height +$5E rises by its Z speed +$2E, which gravity ($4000)
 * pulls. While the Z speed stays negative, or the height does, $00EDDC
 * moves it. Landed: +$40, +$44 and the height cleared, and +$72 counts
 * down: run out, it goes ($010DEA: state $0A, +$49 bit 7 cleared, +$72
 * = $3C), else it lies (state 8, animation $16 with its facing bit).
 * Its caller $010AF0 reads no register.
 */
void sor2_item_fall(uint32_t self) {
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) + sor2_r32(self + OBJ_SPEED_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    const uint32_t vz2 = vz + GRAVITY;
    sor2_w32(self + OBJ_SPEED_Z, vz2);
    if ((vz2 & 0x80000000u) != 0u || (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) {
        (void)sor2_move_in_area(self);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_MOVE_Y, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    const uint16_t timer = (uint16_t)(sor2_r16(self + OBJ_TIMER_72) - 1u);
    sor2_w16(self + OBJ_TIMER_72, timer);
    if ((timer & 0x8000u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x0Au);
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
        sor2_w16(self + OBJ_TIMER_72, 0x3Cu);
        return;
    }
    sor2_w16(self + OBJ_STATE, 8u);
    anim_lying(self);
}

/*
 * @routine $011C24
 *
 * One piece of a broken object: `obj` (A0) is the object whose +$1F
 * names the piece's slot (a signed byte, $20 bytes a slot at $FFFA00);
 * the piece's position +$02, +$06 moves by the X and Y speeds at `speeds`
 * (A4), the Y speed gains $1000, and the piece flickers. Returns the
 * piece (A0) and the next speeds (A4 + 8), which the next call takes
 * ($011BEC calls it seven times down the chain).
 */
sor2_piece_t sor2_item_move_piece(uint32_t obj, uint32_t speeds) {
    const uint16_t off = (uint16_t)((uint16_t)(int16_t)(int8_t)sor2_r8(obj + OBJ_SLOT) << 5);
    const uint32_t piece = SLOTS + (uint32_t)(int32_t)(int16_t)off;
    sor2_w32(piece + OBJ_X, sor2_r32(piece + OBJ_X) + sor2_r32(speeds));
    sor2_w32(piece + OBJ_Y, sor2_r32(piece + OBJ_Y) + sor2_r32(speeds + 4u));
    sor2_w32(speeds + 4u, sor2_r32(speeds + 4u) + 0x1000u);
    flicker(piece);
    return (sor2_piece_t){piece, speeds + 8u};
}

/*
 * @routine $011BEC
 *
 * A broken object's pieces flying (kind $4A, state 2): +$3A counts down;
 * at 0 the chain of slots is freed ($00570A) and it leaves play. Else
 * its seven pieces move ($011C24) with the speeds at $FFA900. Its caller
 * $010AF0 reads no register.
 */
void sor2_item_pieces(uint32_t self) {
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_COUNT_3A) - 1u);
    sor2_w16(self + OBJ_COUNT_3A, count);
    if (count == 0u) {
        sor2_free_slot_chain(self);
        leave_play(self);
        return;
    }
    sor2_piece_t p = {self, PIECE_SPEEDS};
    for (unsigned i = 0; i < 7u; i++) p = sor2_item_move_piece(p.obj, p.speeds);
}

/*
 * @routine $011D86
 *
 * A kind-$4E object falling (state 6): +$40 gains its X speed +$2A, the
 * Z speed +$2E gains gravity ($4000) and the height +$5E rises by the
 * speed it had; when the height is no longer negative it leaves play.
 * Its caller $010AF0 reads no register.
 */
void sor2_item_drop_out(uint32_t self) {
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) + sor2_r32(self + OBJ_SPEED_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) == 0u) leave_play(self);
}


/*
 * @routine $010E7E
 *
 * An object thrown flat (state 6 of kinds $3C-$48; an enemy of kind $0C
 * throws it): +$4A cleared and the thrown hit test ($004B92); when that
 * hit something (+$4A set) it leaves play. Otherwise +$40 gains its X
 * speed +$2A and the count +$2E (a long) goes down by 1. At 0 it lands:
 * +$40, +$44 and the height cleared, state 8, animation $16 with its
 * facing bit, and $00EDDC moves it. Else $00EDDC moves it, and when that
 * clamped X (a wall, D5.B) it falls back: state 4, animation $14 (the
 * whole word), Z speed $FFFE0000, X speed -(+$2A) / 4 (an arithmetic
 * shift), sound $042A. Its caller $010AF0 reads no register.
 */
void sor2_item_thrown_flat(uint32_t self) {
    sor2_w8(self + OBJ_FREEZE, 0u);
    sor2_thrown_hit_test(self);
    if (sor2_r8(self + OBJ_FREEZE) != 0u) {
        leave_play(self);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_MOVE_X) + sor2_r32(self + OBJ_SPEED_X));
    const uint32_t count = sor2_r32(self + OBJ_SPEED_Z) - 1u;
    sor2_w32(self + OBJ_SPEED_Z, count);
    if (count == 0u) {
        sor2_w32(self + OBJ_MOVE_X, 0u);
        sor2_w32(self + OBJ_MOVE_Y, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w16(self + OBJ_STATE, 8u);
        anim_lying(self);
        (void)sor2_move_in_area(self);
        return;
    }
    if (sor2_move_in_area(self).clamped == 0u) return;
    sor2_w16(self + OBJ_STATE, 4u);
    sor2_w16(self + OBJ_ANIM, 0x14u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFE0000u);
    sor2_w32(self + OBJ_SPEED_X, (uint32_t)((int32_t)(0u - sor2_r32(self + OBJ_SPEED_X)) >> 2));
    sor2_sound_request(SOUND_WALL);
}
