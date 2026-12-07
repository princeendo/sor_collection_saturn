/*
 * Kind $30 waiting to be the section's last enemy (table $01E674, M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_ANIM_BASE = 0xC4u,  /* word: added to its animations */
    OBJ_FLAGS_DE = 0xDEu,   /* bit 4: moved this frame */
    SECTION = 0xFFFFFC44u,  /* word */
    SPAWN_NEXT = 0xFFFFFCD2u, /* long: the next enemy spawn record (its byte 1: the section) */
    SOUND_LAST = 0x0001u,
};

/* The animation `anim` with its facing, plus +$C4. */
static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + sor2_r16(self + OBJ_ANIM_BASE)));
}

/*
 * @routine $01EC96
 *
 * A state of kind $30 (table $01E674) for `self` (A2): with no player in
 * play, $01ECF8's wait (then nothing more). Else animation $32 (+ +$C4);
 * when the next spawn record ($FFFCD2) is not for the section $FFFC44
 * (its byte 1 against the section's low byte) and only one enemy object
 * is in use ($00E508): state $1E, animation $38 (+ +$C4) and sound
 * request 1. Then +$DE bit 4 is set (no area move this frame). The
 * dispatcher reads no register it leaves.
 */
void sor2_kind30_last_wait_state(uint32_t self) {
    if (sor2_kind30_no_players(self)) return;
    set_anim(self, 0x0032u);
    const uint8_t section = (uint8_t)sor2_r16(SECTION);
    if (*sor2_data(sor2_r32(SPAWN_NEXT) + 1u, 1u) != section && (uint8_t)sor2_count_enemies() == 1u) {
        sor2_w16(self + OBJ_STATE, 0x001Eu);
        set_anim(self, 0x0038u);
        sor2_sound_request(SOUND_LAST);
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
}
