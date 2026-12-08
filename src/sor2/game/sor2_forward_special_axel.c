/*
 * Axel's forward special $00AF6E (M2.2c; kind 2, state $28: A pressed with Left
 * or Right held, $00ADC0), a hop that the per-kind
 * state tables dispatch to ($00B47A, $00B516), with the object in A2.
 * Its callers read no register it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word: 2 standing */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: the facing */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation's last frame was shown */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the height's speed (16.16) */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 2, landed */
    OBJ_FREEZE = 0x4Au,    /* byte: hit-stop frames */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height (negative: in the air) */
    OBJ_HEALTH = 0x80u,    /* word: the health */
    OBJ_FLAG_9E = 0x9Eu,   /* byte */
    SOUND_LAND = 0x0422u,
};

/*
 * @routine $00AF6E
 *
 * Axel's forward special (a hop) of `self` (A2): the hit and hold reactions first
 * ($00541A, $00552C; taken: nothing more), then the hit-stop +$4A counts
 * down. At the animation's last frame it stands: +$48 bit 2 cleared,
 * height 0, animation 0 with its facing, state 2, +$9E = 0 and the
 * health +$80 less 8. Before it, once landed (+$48 bit 2) it only waits; else the hit
 * test ($004CBE, with the dispatcher's D3.B `d3`), and up to frame 4
 * (signed) the height +$5E moves by +$2E, which grows by $4000; on the
 * ground (neither negative) it lands: +$48 bit 2, sound $0422, height 0.
 */
void sor2_forward_special_axel(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t n = sor2_r8(self + OBJ_FREEZE);
    if (n != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(n - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & ~0x04u));
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w8(self + OBJ_FLAG_9E, 0u);
        sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) - 8u));
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) return;
    sor2_hit_test(self, d3);
    if ((int16_t)sor2_r16(self + OBJ_FRAME) > 4) return;
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    const uint32_t next = vz + 0x4000u;
    sor2_w32(self + OBJ_SPEED_Z, next);
    if ((next & 0x80000000u) != 0u || (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) return;
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) | 0x04u));
    sor2_sound_request(SOUND_LAND);
    sor2_w32(self + OBJ_HEIGHT, 0u);
}
