/*
 * Enemy kinds $16, $34 and $36 (table $01A976), state $34: a hop that
 * throws up to three items (M2.2c, stage 7).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_LANDED = 0x16u,    /* word: 1 once the hop has landed */
    OBJ_FRAME = 0x18u,     /* word: the animation's frame */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte; bit 0: the animation's end */
    OBJ_SPEED_X = 0x2Au,   /* long (on the item) */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height above the shadow */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word */
    OBJ_LEVEL_DF = 0xDFu,  /* byte: 4 and up throws a second item, 5 and up a third */
    SOUND_THROW = 0x0424u,
};

/*
 * @inside $01BBB4. Stand again: the animation 0 (facing kept), state 2,
 * +$CE and +$D0 cleared; the code at $01BBB4 that $01BE08 ends in.
 */
static void stand(uint32_t self) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
}

/* A free item object ($010F6C) with the speeds X `vx` and Z `vz`,
 * launched by self ($01BEF8); false when none is free. */
static bool throw_item(uint32_t self, uint32_t vx, uint32_t vz) {
    const sor2_slot_t slot = sor2_take_item_slot();
    if (!slot.found) return false;
    sor2_w32(slot.obj + OBJ_SPEED_X, vx);
    sor2_w32(slot.obj + OBJ_SPEED_Z, vz);
    sor2_kind16_launch_item(slot.obj, self);
    return true;
}

/* Frame 4 after landing: up to three items ($01BE78). */
static void throw_items(uint32_t self) {
    if (!throw_item(self, 0xFFFA0000u, 0x00080000u)) return;
    sor2_sound_request(SOUND_THROW);
    if (sor2_r8(self + OBJ_LEVEL_DF) < 4u) return;
    if (!throw_item(self, 0xFFF80000u, 0x00060000u)) return;
    if (sor2_r8(self + OBJ_LEVEL_DF) < 5u) return;
    (void)throw_item(self, 0xFFF60000u, 0x00040000u);
}

/*
 * @routine $01BE08
 *
 * The hit and held reactions first ($00541A, $00552C; either taken ends
 * the frame). On frames 3 to 8 (+$18, unsigned) the hop falls: the height
 * +$5E gains the Z speed +$2E, which gains $6000; when the height is not
 * negative it lands (+$5E and +$2E cleared, +$16 = 1). Once landed (+$16
 * = 1): on frame 9 a new hop (+$5E = 0, Z speed $FFF70000); on frame 4 it
 * throws items: one (X speed $FFFA0000, Z speed $80000; sound $0424), a
 * second with +$DF from 4 ($FFF80000, $60000) and a third from 5
 * ($FFF60000, $40000), each a free item object ($010F6C; none ends the
 * throw) launched by $01BEF8. Then at the animation's end (+$1E bit 0)
 * it stands again ($01BBB4). The dispatcher reads no register it leaves.
 */
void sor2_kind16_hop_throw_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame >= 3u && frame <= 8u) {
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + 0x00006000u);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + vz;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0u);
            sor2_w16(self + OBJ_LANDED, 1u);
        }
    }
    if (sor2_r16(self + OBJ_LANDED) == 1u) {
        const uint16_t now = sor2_r16(self + OBJ_FRAME);
        if (now == 9u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0xFFF70000u);
        } else if (now == 4u) {
            throw_items(self);
        }
    }
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) stand(self);
}
