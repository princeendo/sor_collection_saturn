/*
 * Enemy kinds $24 (state table $011DB0) and $26 (table $012948), Stages
 * 4 and 5 (M2.2c): an attack that chains into the next when it lands
 * (+$C2 bit 1), and kind $26 turning back.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS = 0x1Eu,     /* byte; bit 0: the animation has ended */
    OBJ_HIT = 0x49u,       /* byte; bit 1: the attack landed */
    OBJ_CHAIN = 0xC1u,     /* byte: kind $26's attacks so far */
    OBJ_LANDED = 0xC2u,    /* byte; bit 1: an attack of the chain landed */
    OBJ_CB = 0xCBu,        /* byte */
    OBJ_CE = 0xCEu,        /* word */
    OBJ_COUNT = 0xD0u,     /* word: kind $24's attacks so far */
    OBJ_DE = 0xDEu,        /* byte */
    SOUND_CHAIN1 = 0x074Cu,
    SOUND_CHAIN2 = 0x074Du,
};

static void set_state(uint32_t self, uint16_t state, uint16_t anim) {
    sor2_w16(self + OBJ_STATE, state);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* The reactions ($00541A, $00552C), the wait ($0127B4) and, until the
 * animation ends, the attack against the players ($004FB2, `d3`), with
 * +$C2 bit 1 set when it lands. True: nothing more this frame. */
static bool attack_frame(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self) || sor2_kind24_wait(self)) return true;
    if ((sor2_r8(self + OBJ_FLAGS) & 0x01u) != 0u) return false;
    sor2_enemy_hit_test(self, d3);
    if ((sor2_r8(self + OBJ_HIT) & 0x02u) != 0u) or8(self + OBJ_LANDED, 0x02u);
    return true;
}

/*
 * @routine $0124A2
 *
 * Kind $24's state $18, an attack (`d3`: the dispatcher's D3.B, for
 * $004FB2): as attack_frame until its animation ends. Then by +$D0 (the
 * attacks so far, + 1): 0 and landed, +$CE 0, state $16 (animation $32)
 * and sound $074C; 1 and landed, +$CE 0, state $18 (animation $34) and
 * sound $074D; else (above 1, or not landed) +$D0 and +$CE 0, state 2
 * (animation 0). +$C2 bit 1 is cleared. The pass reads no register it
 * leaves.
 */
void sor2_kind36_attack_chain(uint32_t self, uint8_t d3) {
    if (attack_frame(self, d3)) return;
    const uint16_t n = sor2_r16(self + OBJ_COUNT);
    bool next = false;
    if (n <= 1u) {
        sor2_w16(self + OBJ_COUNT, (uint16_t)(n + 1u));
        next = (sor2_r8(self + OBJ_LANDED) & 0x02u) != 0u;
    }
    if (next) {
        sor2_w16(self + OBJ_CE, 0u);
        if (n == 0u) {
            set_state(self, 0x0016u, 0x0032u);
            sor2_sound_request(SOUND_CHAIN1);
        } else {
            set_state(self, 0x0018u, 0x0034u);
            sor2_sound_request(SOUND_CHAIN2);
        }
    } else {
        sor2_w16(self + OBJ_COUNT, 0u);
        sor2_w16(self + OBJ_CE, 0u);
        set_state(self, 0x0002u, 0x0000u);
    }
    clr8(self + OBJ_LANDED, 0x02u);
}

/*
 * @routine $01342A
 *
 * Kind $26's state $18, as $0124A2 with the count in the byte +$C1 and
 * no sounds: 0 and landed, state $16 (animation $32); 1 and landed,
 * +$CE's first byte $FF and state $18 (animation $34); else +$C1, +$CE
 * and +$D0 0, state 2 (animation 0). +$C2 bit 1 is cleared. The pass
 * reads no register it leaves.
 */
void sor2_kind38_attack_chain(uint32_t self, uint8_t d3) {
    if (attack_frame(self, d3)) return;
    const uint8_t n = sor2_r8(self + OBJ_CHAIN);
    bool next = false;
    if (n <= 1u) {
        sor2_w8(self + OBJ_CHAIN, (uint8_t)(n + 1u));
        next = (sor2_r8(self + OBJ_LANDED) & 0x02u) != 0u;
    }
    if (next) {
        if (n == 0u) {
            set_state(self, 0x0016u, 0x0032u);
        } else {
            sor2_w8(self + OBJ_CE, 0xFFu);
            set_state(self, 0x0018u, 0x0034u);
        }
    } else {
        sor2_w8(self + OBJ_CHAIN, 0u);
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_COUNT, 0u);
        set_state(self, 0x0002u, 0x0000u);
    }
    clr8(self + OBJ_LANDED, 0x02u);
}

/*
 * @routine $013954
 *
 * Kind $26's state $32: +$49 bit 7 cleared; when the animation has ended
 * (+$1E bit 0), +$CB = $B4, the stage 6 sounds ($013A34), +$DE bit 0
 * cleared, the facing turned (+$0E ^ 1), +$49 bit 7 set and bits 4 and 5
 * cleared, +$CE and +$D0 0 and state 2 (animation 0). The pass reads no
 * register it leaves.
 */
void sor2_kind38_turn_back(uint32_t self) {
    clr8(self + OBJ_HIT, 0x80u);
    if ((sor2_r8(self + OBJ_FLAGS) & 0x01u) == 0u) return;
    sor2_w8(self + OBJ_CB, 0xB4u);
    sor2_kind26_stage6_sounds();
    clr8(self + OBJ_DE, 0x01u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
    or8(self + OBJ_HIT, 0x80u);
    clr8(self + OBJ_HIT, 0x30u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
    set_state(self, 0x0002u, 0x0000u);
}
