/*
 * Enemy kind $20 (M2.2c): its state $28 handler, which the enemy
 * dispatcher ($00DD9E) reaches through the kind's state table at $0199C0
 * (a long a state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* bit 0 */
    OBJ_SPEED_Z = 0x2Eu,  /* long: the height's speed */
    OBJ_FLAGS_49 = 0x49u, /* bit 0, 4 held, 5 holding, 7 a candidate */
    OBJ_HEIGHT = 0x5Eu,   /* long; its high word the height (negative: above) */
    OBJ_HOLDING = 0x86u,  /* long: the object held */
    OBJ_HELD_BY = 0x8Au,  /* long: the holder */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word */
    GRAVITY = 0x4000u,    /* added to the height's speed each frame */
    GRAB_RANGE = 0x1Fu,   /* |dX| + |dY| up to this grabs the target */
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $01A4FA
 *
 * State $28 of kind $20 (table $0199C0): `self` (A2) drops onto a player.
 * The hit and hold reactions first ($00541A, $00552C; taken: nothing
 * more). The height +$5E falls by its speed +$2E, which grows by $4000;
 * while the height word is negative it is still in the air. Landed
 * (height 0), it grabs the strict target ($00F342) when there is one at
 * |dX| + |dY| up to $1F whose +$49 has bit 7 set and bits 4 and 5 clear
 * and whose height word is 0: the target's +$49 bit 0 cleared (set again
 * when self faces right), its bit 4 set, self's bit 5 set, the links
 * +$86/+$8A (self holds it), the target in animation | $0C and state $0C
 * facing the other way from self, self's +$D0 = $0F and +$CE = 0, then
 * the hold reaction ($00552C), whose result changes nothing. Otherwise
 * (code shared at $01A444) it stands: animation | $20, state $26. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind20_drop_grab(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    sor2_w32(self + OBJ_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z) + GRAVITY);
    if ((sor2_r16(self + OBJ_HEIGHT) & 0x8000u) != 0u) return;
    sor2_w16(self + OBJ_HEIGHT, 0u);
    const sor2_target_t t = sor2_pick_target_strict(self);
    const uint32_t obj = t.target;
    if (!t.found || t.dist > GRAB_RANGE || (sor2_r8(obj + OBJ_FLAGS_49) & 0x80u) == 0u ||
        (sor2_r8(obj + OBJ_FLAGS_49) & 0x10u) != 0u || (sor2_r8(obj + OBJ_FLAGS_49) & 0x20u) != 0u ||
        sor2_r16(obj + OBJ_HEIGHT) != 0u) {
        /* $01A444 */
        sor2_w16(self + OBJ_HEIGHT, 0u);
        set_anim(self, 0x20u);
        sor2_w16(self + OBJ_STATE, 0x26u);
        return;
    }
    clear8(obj + OBJ_FLAGS_49, 0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) or8(obj + OBJ_FLAGS_49, 0x01u);
    or8(self + OBJ_FLAGS_49, 0x20u);
    or8(obj + OBJ_FLAGS_49, 0x10u);
    sor2_w32(self + OBJ_HOLDING, obj);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w32(obj + OBJ_HELD_BY, self);
    sor2_w32(obj + OBJ_HOLDING, 0u);
    set_anim(obj, 0x0Cu);
    sor2_w16(obj + OBJ_STATE, 0x0Cu);
    const uint16_t away = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) ^ 1u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 0xFFFEu) | away));
    sor2_w16(self + OBJ_D0, 0x0Fu);
    sor2_w16(self + OBJ_CE, 0u);
    (void)sor2_hold_reaction(self);
}
