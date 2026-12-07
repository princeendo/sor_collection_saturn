/*
 * Kind $14's shot (table $01C110, M2.2c): the state that fires an item
 * object at a frame of its animation, and the shot it spawns.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_X = 0x02u,         /* long */
    OBJ_Y = 0x06u,         /* long */
    OBJ_SPRITE = 0x0Au,    /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 */
    OBJ_ANIM_TICK = 0x16u, /* word */
    OBJ_FRAME = 0x18u,     /* word */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte: bit 0 */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_HEIGHT = 0x28u,    /* word */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_OWNER = 0x34u,     /* long */
    OBJ_TIMER_4C = 0x4Cu,  /* word */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_OFFSET_Y = 0x5Eu,  /* long */
    OBJ_BOX_66 = 0x66u,    /* three words */
    OBJ_GRAVITY = 0x78u,   /* long */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 4: moved this frame */
    SHOT_KIND = 0x46u,
    SHOT_SPRITE = 0x024Au,
    SHOT_ANIM = 0x14u,
    SOUND_SHOT = 0x0220u,
    SOUND_SHOT_VOICE = 0x043Du,
};

/*
 * @routine $01D34E
 *
 * Kind $14's shot: in a free item object ($010F6C; none: nothing), owner
 * +$34 = `self` (A2), kind $46, sprite $24A, +$1E = $1C, placed at self's
 * shadow with offsets ($FFED0000, $FFB50000) ($010FC8), animation $14
 * with self's facing ($011004), state $0C, +$66, +$68 and +$6A = 8,
 * height +$28 = $10, X speed +$2A = a random word - $8000 (a long), Z
 * speed +$2E = $FFFA0000, gravity +$78 = a random word / 2 + $3000, the
 * animation's facing bit from self's +$0F, the offset +$5A moved into its
 * shadow and position X (+$5A cleared), its shadow Y + $00500000, +$5E =
 * $FFB50000, +$4C = a random number below $C8 + $50 ($00F6A0), then sound
 * requests $0220 and $043D. Its caller ($01D326) reads no register it
 * leaves.
 */
void sor2_kind14_spawn_shot(uint32_t self) {
    const sor2_slot_t slot = sor2_take_item_slot();
    if (!slot.found) return;
    const uint32_t obj = slot.obj;
    sor2_w32(obj + OBJ_OWNER, self);
    sor2_w16(obj + OBJ_KIND, SHOT_KIND);
    sor2_w16(obj + OBJ_SPRITE, SHOT_SPRITE);
    sor2_w8(obj + OBJ_FLAGS_1E, 0x1Cu);
    sor2_place_at_shadow(obj, self, 0xFFED0000u, 0xFFB50000u);
    (void)sor2_anim_with_facing(obj, self, SHOT_ANIM);
    sor2_w16(obj + OBJ_STATE, 0x000Cu);
    for (unsigned i = 0; i < 3u; i++) sor2_w16(obj + OBJ_BOX_66 + 2u * i, 8u);
    sor2_w16(obj + OBJ_HEIGHT, 0x0010u);
    sor2_w32(obj + OBJ_SPEED_X, (uint32_t)sor2_random() - 0x8000u);
    sor2_w32(obj + OBJ_SPEED_Z, 0xFFFA0000u);
    sor2_w32(obj + OBJ_GRAVITY, ((uint32_t)sor2_random() >> 1) + 0x3000u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu));
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) | 0x01u));
    const uint32_t dx = sor2_r32(obj + OBJ_OFFSET_X);
    sor2_w32(obj + OBJ_OFFSET_X, 0u);
    sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(obj + OBJ_SHADOW_X) + dx);
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx);
    sor2_w32(obj + OBJ_SHADOW_Y, sor2_r32(obj + OBJ_SHADOW_Y) + 0x00500000u);
    sor2_w32(obj + OBJ_OFFSET_Y, 0xFFB50000u);
    sor2_w16(obj + OBJ_TIMER_4C, (uint16_t)(sor2_random_below(0x00C8u) + 0x50u));
    sor2_sound_request(SOUND_SHOT);
    sor2_sound_request(SOUND_SHOT_VOICE);
}

/*
 * @routine $01D30E
 *
 * A state of kind $14 (table $01C110) for `self` (A2): when +$1E bit 0
 * is set, state $2E, the animation keeps only its facing bit, and Y +$06
 * moves down by $10 (a long add of $00100000); otherwise at frame 2 of
 * the animation with +$16 = 1 the shot ($01D34E). Either way +$DE bit 4
 * is set (no area move this frame). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind14_shoot_state(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x002Eu);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
        sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + 0x00100000u);
    } else if (sor2_r16(self + OBJ_FRAME) == 2u && sor2_r16(self + OBJ_ANIM_TICK) == 1u) {
        sor2_kind14_spawn_shot(self);
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
}
