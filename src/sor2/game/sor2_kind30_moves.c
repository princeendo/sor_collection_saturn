/*
 * Enemy kind $30 (M2.2c): helpers of the handlers that the enemy
 * dispatcher ($00DD9E) reaches through its state table at $01E674.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_TAG = 0x0Au,       /* word: the picture */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_LINK = 0x1Fu,      /* byte: the first slot of its chain */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_PART = 0xAAu,      /* long: its other object */
    OBJ_TAG_COPY = 0xB0u,  /* word */
    OBJ_ANIM_BASE = 0xC4u, /* word: added to its animations */
    SLOTS = 0xFFFFFA60u,   /* effect slots, $20 bytes apart */
    SLOT_SIZE = 0x20u,
    SOUND_FLAP = 0x0230u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $01E864
 *
 * Set up kind $30 `self` (A2) with the item object `part` (A3) its caller
 * took ($010F6C): +$AA = part; part's kind $30, +$1E cleared, state $2A,
 * shadow Y +$24 = 0 and chain +$1F = 3; self's +$B0 = its picture +$0A.
 * Then the 13 effect slots from $FFFA60 are chained: each one's state
 * word $FFFF and +$1E cleared, +$1F the next link (4 to 15), the last's
 * +$1F $FF. Its caller ($01E762) reads no register it leaves.
 */
void sor2_kind30_setup(uint32_t self, uint32_t part) {
    sor2_w32(self + OBJ_PART, part);
    sor2_w16(part + OBJ_KIND, 0x30u);
    sor2_w8(part + OBJ_VISIBLE, 0u);
    sor2_w16(part + OBJ_STATE, 0x2Au);
    sor2_w32(part + OBJ_SHADOW_Y, 0u);
    uint8_t link = 3u;
    sor2_w8(part + OBJ_LINK, link);
    sor2_w16(self + OBJ_TAG_COPY, sor2_r16(self + OBJ_TAG));
    uint32_t slot = SLOTS;
    for (unsigned i = 0; i < 12u; i++, slot += SLOT_SIZE) {
        sor2_w16(slot + OBJ_STATE, 0xFFFFu);
        sor2_w8(slot + OBJ_VISIBLE, 0u);
        link++;
        sor2_w8(slot + OBJ_LINK, link);
    }
    sor2_w16(slot + OBJ_STATE, 0xFFFFu);
    sor2_w8(slot + OBJ_VISIBLE, 0u);
    sor2_w8(slot + OBJ_LINK, 0xFFu);
}

/*
 * @inside $01ECF8 (no spec: it returns past its caller, ADDQ #4,A7)
 *
 * Kind $30 `self` (A2) with no player in play: false at once when player
 * 1 or player 2 is in play ($00E610, $00E624; the caller goes on).
 * Otherwise, unless the animation (bit 0 clear) is already +$C4 + $36,
 * frame +$18 = $0C and animation $36 + +$C4 (keeping the facing bit);
 * then on frame $0B with +$16 = 1, sound $0230; and true: the original
 * returns past its caller ($01EBC0, $01EC96), which must return at once.
 * For those callers' lifts; their specs check it.
 */
bool sor2_kind30_no_players(uint32_t self) {
    if (sor2_player1_in_play()) return false;
    if (sor2_player2_in_play()) return false;
    const uint16_t anim = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0xFFFEu);
    const uint16_t want = (uint16_t)(sor2_r16(self + OBJ_ANIM_BASE) + 0x36u);
    if (anim != want) {
        sor2_w16(self + OBJ_FRAME, 0x0Cu);
        set_anim(self, 0x36u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + sor2_r16(self + OBJ_ANIM_BASE)));
    }
    if (sor2_r16(self + OBJ_FRAME) == 0x0Bu && sor2_r16(self + OBJ_ANIM_16) == 1u) sor2_sound_request(SOUND_FLAP);
    return true;
}
