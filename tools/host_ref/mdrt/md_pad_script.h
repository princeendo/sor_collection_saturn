/*
 * A two-port input script's button sets (pad_script.h) on the Mega Drive
 * runtime's three-button pads (M2.2a). Host-only.
 */
#ifndef MD_PAD_SCRIPT_H
#define MD_PAD_SCRIPT_H

#include "md_bus.h"
#include "pad_script.h"

/* A script button set as a pad mask; false (with a message) for X, Y, Z or M. */
static inline bool md_pad_mask(uint16_t buttons, uint16_t *out) {
    static const struct { uint16_t letter, md; } map[] = {
        { PAD_S, MD_BTN_START }, { PAD_A, MD_BTN_A }, { PAD_B, MD_BTN_B }, { PAD_C, MD_BTN_C },
        { PAD_U, MD_BTN_UP }, { PAD_D, MD_BTN_DOWN }, { PAD_L, MD_BTN_LEFT }, { PAD_R, MD_BTN_RIGHT },
    };
    if ((buttons & PAD_SIX_BUTTON) != 0u) {
        fputs("X, Y, Z and M are six-button letters; the pad model has three buttons\n", stderr);
        return false;
    }
    *out = 0u;
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if ((buttons & map[i].letter) != 0u) *out |= map[i].md;
    }
    return true;
}

/* Set both ports from a span; false for a letter the pads do not have. */
static inline bool md_pad_apply(md_system_t *sys, const pad_span_t *span) {
    uint16_t p1 = 0u;
    uint16_t p2 = 0u;
    if (!md_pad_mask(span->pad[0], &p1) || !md_pad_mask(span->pad[1], &p2)) return false;
    md_system_set_pad(sys, 0, p1);
    md_system_set_pad(sys, 1, p2);
    return true;
}

/*
 * Coverage runs only (EXP-0062; player 2 since M2.2a): each player's life
 * (+$80 of the objects at $FFEF00 and $FFF000, Streets of Rage 2) back to
 * 104 while the object is in use and the life is 1-103.
 */
static inline void md_sor2_hold_life(uint8_t *wram) {
    for (uint32_t obj = 0xEF00u; obj <= 0xF000u; obj += 0x100u) {
        const uint16_t in_use = (uint16_t)((wram[obj] << 8) | wram[obj + 1u]);
        const uint16_t life = (uint16_t)((wram[obj + 0x80u] << 8) | wram[obj + 0x81u]);
        if (in_use != 0u && life >= 1u && life < 104u) {
            wram[obj + 0x80u] = 0u;
            wram[obj + 0x81u] = 104u;
        }
    }
}

#endif
