/*
 * SoR2 native game logic: enemy kind $3A (table $0207F2; M2.2c, Stage 3)
 * building its chain and flying at the players.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_Y = 0x06u,          /* long */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_LINK = 0x10u,       /* word: $FFFF for none */
    OBJ_SHADOW_Y = 0x24u,   /* long */
    OBJ_FLAGS_48 = 0x48u,   /* byte */
    OBJ_FLAGS_49 = 0x49u,   /* byte: bit 2 hit, bit 7 in play */
    OBJ_HEIGHT = 0x5Eu,     /* long */
    OBJ_SOUND_WAIT = 0xC0u, /* word: frames to the next sound */
    STATE_HIT = 0x04u,
    STATE_WAIT = 0x18u,
    ANIM_FLY = 0x30u,
    START_HEIGHT = 0xFFC00000u,
    CHAIN_LINKS = 7u,
    CHAIN_END_Y = 0x00600000u, /* $0208C4's fixed point, in Y */
    SOUND_FLY = 0x0451u,
    SOUND_HIT = 0x0452u,
    SOUND_WAIT_RANGE = 0xC8u,
    SOUND_WAIT_BASE = 0xA0u,
};

/*
 * @inside $020B4C
 *
 * Kind $3A's hit check, called by $02099C only: when +$49 bit 2 is set
 * (it was hit), +$48 keeps only bit 0, +$49 loses bits 2, 5 and 6 and
 * gains bit 7, no link (+$10 = $FFFF), sound $0452, and state 4; then it
 * returns past $02099C to the dispatcher (ADDQ #4,A7; RTS), shown here as
 * true. It leaves +$49 in D6, which no caller reads.
 */
static bool kind58_take_hit(uint32_t self) {
    const uint8_t flags = sor2_r8(self + OBJ_FLAGS_49);
    if ((flags & 0x04u) == 0u) return false;
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & 0x01u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) & ~0x64u) | 0x80u));
    sor2_w16(self + OBJ_LINK, 0xFFFFu);
    sor2_sound_request(SOUND_HIT);
    sor2_w16(self + OBJ_STATE, STATE_HIT);
    return true;
}

/*
 * @routine $02099C
 *
 * Kind $3A state 2, flying: unless it was hit ($020B4C, which ends the
 * state there), it attacks the players ($004FB2, with the D3.B `d3` it
 * is given: the dispatcher's, or the one $0208C4 leaves for $020822).
 * +$C0 counts down; past 0 it is reloaded with $A0 + a random number
 * below $C8 ($00F6A0) and sound $0451 is requested. Animation $30 (the
 * facing kept), then a step of its flight ($0209E0). The dispatcher
 * reads no register it leaves.
 */
void sor2_kind58_fly_attack_state(uint32_t self, uint8_t d3) {
    if (kind58_take_hit(self)) return;
    sor2_enemy_hit_test(self, d3);
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_SOUND_WAIT) - 1u);
    sor2_w16(self + OBJ_SOUND_WAIT, wait);
    if ((wait & 0x8000u) != 0u) {
        sor2_w16(self + OBJ_SOUND_WAIT, (uint16_t)(sor2_random_below(SOUND_WAIT_RANGE) + SOUND_WAIT_BASE));
        sor2_sound_request(SOUND_FLY);
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_FLY));
    sor2_kind58_fly_step(self);
}

/*
 * @routine $020822
 *
 * Kind $3A state $14, its start: height +$5E = -$40 (16.16) and Y +$06
 * raised by as much. With fewer than seven effect slots free ($00E390)
 * it waits for them. Otherwise +$C0 = 0, state $18, animation 0 (the
 * facing kept), +$49 bit 7 cleared, a chain of seven links ($020884)
 * placed ($0208C4), and one turn of state 2 ($02099C, its tail) with
 * the low byte of the Y step $0208C4 leaves in D3. The dispatcher reads
 * no register it leaves.
 */
void sor2_kind58_build_chain_state(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, START_HEIGHT);
    sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + START_HEIGHT);
    if (sor2_count_free_effects() < CHAIN_LINKS) return;
    sor2_w16(self + OBJ_SOUND_WAIT, 0u);
    sor2_w16(self + OBJ_STATE, STATE_WAIT);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    uint32_t prev = self;
    for (unsigned i = 0; i < CHAIN_LINKS; i++) prev = sor2_kind58_add_link(prev, self);
    const uint32_t y = sor2_r32(self + OBJ_SHADOW_Y) + sor2_r32(self + OBJ_HEIGHT) - 0x00200000u;
    const uint8_t d3 = (uint8_t)((CHAIN_END_Y - y) >> 3);
    sor2_kind58_place_links(self);
    sor2_kind58_fly_attack_state(self, d3);
}
