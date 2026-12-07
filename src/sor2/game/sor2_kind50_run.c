/*
 * Enemy kind $32 (50) (table $01F626; M2.2c, Stage 8): its run state.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* byte; bit 0 */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_MOVE_X = 0x40u,   /* long */
    OBJ_ACCEL_X = 0xAAu,  /* long */
    OBJ_COUNT_D0 = 0xD0u, /* word */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

/*
 * @routine $020442
 *
 * A state of kind $32: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). The count +$D0 goes down; at 0, +$AA =
 * $FFFF8000, state $34 and animation $1E. Otherwise `self` (A2) moves by
 * +$2A (negated in +$40 when facing right, +$0F bit 0 clear), which gains
 * +$AA, and with a player in play ($00F342) within 8 in depth and from
 * $5B to $6E in X (unsigned) it attacks: +$AA = $FFFF4000, animation
 * $3C, state $38 and sound $022D. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind50_run_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
    sor2_w16(self + OBJ_COUNT_D0, n);
    if (n == 0u) {
        sor2_w32(self + OBJ_ACCEL_X, 0xFFFF8000u);
        sor2_w16(self + OBJ_STATE, 0x0034u);
        set_anim(self, 0x001Eu);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + sor2_r32(self + OBJ_ACCEL_X));
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w32(self + OBJ_MOVE_X, 0u - sor2_r32(self + OBJ_MOVE_X));
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found || t.dy > 0x0008u || t.dx <= 0x005Au || t.dx > 0x006Eu) return;
    sor2_w32(self + OBJ_ACCEL_X, 0xFFFF4000u);
    set_anim(self, 0x003Cu);
    sor2_w16(self + OBJ_STATE, 0x0038u);
    sor2_sound_request(0x022Du);
}
