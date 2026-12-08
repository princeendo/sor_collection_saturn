/*
 * Enemy kind $32 (table $01F626): the state while a player holds it
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_48 = 0x48u,  /* bit 7: knocked loose */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4: held; 5: holding; 7 */
    OBJ_4A = 0x4Au,        /* byte */
    OBJ_TIMER = 0x50u,     /* word */
    OBJ_HELD_BY = 0x8Au,   /* long: the object holding it */
    OBJ_GRIP = 0xC8u,      /* byte: counts down while thrown */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word */
    LOOSE_ANIMS = 0x02022Cu, /* words by the holder's kind */
    BEHIND_LOOSE_ANIMS = 0x020282u, /* the same, held from behind */
    HOLDER_KNEES = 0x1Cu,  /* the holder's state that costs a grip, held from behind */
    HOLDER_THROWS = 0x1Au, /* the holder's throwing state */
};

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @inside $01FDCE. Free again: bit 7 of +$49 set and its bits 4 and 5
 * cleared, +$CE and +$D0 cleared, the animation 0 (facing kept), state
 * 2; the code at $01FDCE that $01FCBC, $01FCFC, $01FD6E, $0201DA,
 * $020258 and $0202D8 end in. Exported for $01FD6E (sor2_kind32_hold_end.c).
 */
void sor2_kind32_free_again(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $0201DA
 *
 * Held. Knocked loose (bit 7 of +$48): state $10, +$4A = 0, and the
 * animation (facing kept) by the holder A3 = +$8A: $2A when its kind
 * +$0C is 4 and its animation +$0E at least $4E, $2C when its kind is 0
 * and its animation at least $50 (unsigned), else the word at
 * LOOSE_ANIMS + its kind. Otherwise, when the holder no longer holds
 * (bit 5 of its +$49 clear) it is free again ($01FDCE). Else the hit
 * reaction ($00541A, which ends the frame when it starts one); then
 * while the holder throws (state $1A) the grip +$C8 counts down, and
 * below 0 (a byte) it breaks free: bit 4 of +$49 and the holder's bit 5
 * cleared, +$50 = $19, the animation $3E, state $28. The dispatcher
 * reads no register it leaves.
 */
void sor2_kind32_held_state(uint32_t self) {
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x10u);
        sor2_w8(self + OBJ_4A, 0u);
        const uint16_t kind = sor2_r16(holder + OBJ_KIND);
        const uint16_t anim = sor2_r16(holder + OBJ_ANIM);
        uint16_t bits;
        if (kind == 4u && anim >= 0x4Eu) {
            bits = 0x2Au;
        } else if (kind == 0u && anim >= 0x50u) {
            bits = 0x2Cu;
        } else {
            bits = sor2_be16(sor2_data((uint32_t)((int32_t)LOOSE_ANIMS + (int16_t)kind), 2u));
        }
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
        return;
    }
    if ((sor2_r8(holder + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_kind32_free_again(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(holder + OBJ_STATE) != HOLDER_THROWS) return;
    const uint8_t grip = (uint8_t)(sor2_r8(self + OBJ_GRIP) - 1u);
    sor2_w8(self + OBJ_GRIP, grip);
    if ((grip & 0x80u) == 0u) return;
    clear8(self + OBJ_FLAGS_49, 0x10u);
    clear8(holder + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_TIMER, 0x19u);
    set_anim(self, 0x3Eu);
    sor2_w16(self + OBJ_STATE, 0x28u);
}

/*
 * @routine $020258
 *
 * Kind $32's state $0E, held from behind (a player's grab, then a jump
 * over it). Knocked loose (bit 7 of +$48): state $12, +$4A = 0, and the
 * animation (facing kept) the word at BEHIND_LOOSE_ANIMS + the holder's
 * (A3 = +$8A) kind +$0C. Otherwise, when the holder no longer holds (bit
 * 5 of its +$49 clear) it is free again ($01FDCE). Else the hit reaction
 * ($00541A, which ends the frame when it starts one); then while the
 * holder is in state $1C the grip +$C8 counts down, and below 0 (a byte)
 * it breaks free: bit 4 of +$49 and the holder's bit 5 cleared, +$50 =
 * $19, the animation $3E, state $28. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind32_held_behind_state(uint32_t self) {
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x12u);
        sor2_w8(self + OBJ_4A, 0u);
        const uint16_t kind = sor2_r16(holder + OBJ_KIND);
        set_anim(self, sor2_be16(sor2_data((uint32_t)((int32_t)BEHIND_LOOSE_ANIMS + (int16_t)kind), 2u)));
        return;
    }
    if ((sor2_r8(holder + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_kind32_free_again(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(holder + OBJ_STATE) != HOLDER_KNEES) return;
    const uint8_t grip = (uint8_t)(sor2_r8(self + OBJ_GRIP) - 1u);
    sor2_w8(self + OBJ_GRIP, grip);
    if ((grip & 0x80u) == 0u) return;
    clear8(self + OBJ_FLAGS_49, 0x10u);
    clear8(holder + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_TIMER, 0x19u);
    set_anim(self, 0x3Eu);
    sor2_w16(self + OBJ_STATE, 0x28u);
}
