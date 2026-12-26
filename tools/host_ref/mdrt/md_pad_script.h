/*
 * A two-port input script's button sets (pad_script.h) on the Mega Drive
 * runtime's pads (M2.2a; six buttons M4.1a). Host-only.
 */
#ifndef MD_PAD_SCRIPT_H
#define MD_PAD_SCRIPT_H

#include <string.h>

#include "md_bus.h"
#include "pad_script.h"

/* A script button set as a pad mask; false (with a message) for X, Y, Z or M
 * on a three-button pad. */
static inline bool md_pad_mask(uint16_t buttons, bool six_button, uint16_t *out) {
    static const struct { uint16_t letter, md; } map[] = {
        { PAD_S, MD_BTN_START }, { PAD_A, MD_BTN_A }, { PAD_B, MD_BTN_B }, { PAD_C, MD_BTN_C },
        { PAD_U, MD_BTN_UP }, { PAD_D, MD_BTN_DOWN }, { PAD_L, MD_BTN_LEFT }, { PAD_R, MD_BTN_RIGHT },
        { PAD_X, MD_BTN_X }, { PAD_Y, MD_BTN_Y }, { PAD_Z, MD_BTN_Z }, { PAD_M, MD_BTN_MODE },
    };
    if (!six_button && (buttons & PAD_SIX_BUTTON) != 0u) {
        fputs("X, Y, Z and M need --six-button\n", stderr);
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
    if (!md_pad_mask(span->pad[0], sys->six_button, &p1) ||
        !md_pad_mask(span->pad[1], sys->six_button, &p2)) return false;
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

/*
 * The same for Streets of Rage 1 (M3.1b-ref): life is the word +$32 of the
 * objects at $FFB800 and $FFB880, full at 80. Only in play (mode word
 * $FFFF00 = $16): other modes use these slots for other objects. Not while the
 * players fight each other ($FFFA43, set at $011FB6), or that fight never ends.
 */
static inline void md_sor1_hold_life(uint8_t *wram) {
    if (wram[0xFF00u] != 0u || wram[0xFF01u] != 0x16u || wram[0xFA43u] != 0u) return;
    for (uint32_t obj = 0xB800u; obj <= 0xB880u; obj += 0x80u) {
        const uint16_t life = (uint16_t)((wram[obj + 0x32u] << 8) | wram[obj + 0x33u]);
        if (wram[obj] != 0u && life >= 1u && life < 80u) {
            wram[obj + 0x32u] = 0u;
            wram[obj + 0x33u] = 80u;
        }
    }
}

/*
 * The same for Streets of Rage 3 (M4.1a, all three cartridges): life is the
 * byte +$6C of the objects at $FFDF00 and $FFE000, full at the byte +$6D.
 * Only in play (mode word $FFFB00 = $0E, not the battle mode's $32) and
 * while the player's state word is that of a living one (below $5A).
 */
static inline void md_sor3_hold_life(uint8_t *wram) {
    if (wram[0xFB00u] != 0u || wram[0xFB01u] != 0x0Eu) return;
    for (uint32_t obj = 0xDF00u; obj <= 0xE000u; obj += 0x100u) {
        const uint16_t state = (uint16_t)((wram[obj] << 8) | wram[obj + 1u]);
        const uint8_t full = wram[obj + 0x6Du];
        if (state != 0u && state < 0x5Au && wram[obj + 0x6Cu] >= 1u && wram[obj + 0x6Cu] < full) {
            wram[obj + 0x6Cu] = full;
        }
    }
}

typedef void (*md_hold_life_fn)(uint8_t *wram);

/* The cartridge's product code ($180) starts with code. */
static inline bool md_rom_is(const uint8_t *rom, uint32_t size, const char *code) {
    const size_t len = strlen(code);
    return size >= 0x180u + len && memcmp(rom + 0x180u, code, len) == 0;
}

#define MD_CODE_SOR1 "MK 00001019-"
#define MD_CODE_SOR2 "GM MK-1054 "
#define MD_CODE_SOR3 "GM MK-1539 "    /* USA and Europe */
#define MD_CODE_SOR3_JP "GM   G-4116-" /* Bare Knuckle III */

/* --hold-life for this cartridge; NULL when its life addresses are not known. */
static inline md_hold_life_fn md_hold_life_for(const uint8_t *rom, uint32_t size) {
    if (md_rom_is(rom, size, MD_CODE_SOR1)) return md_sor1_hold_life;
    if (md_rom_is(rom, size, MD_CODE_SOR2)) return md_sor2_hold_life;
    if (md_rom_is(rom, size, MD_CODE_SOR3) || md_rom_is(rom, size, MD_CODE_SOR3_JP)) return md_sor3_hold_life;
    return NULL;
}

/*
 * --start-stage N (1-8), after each frame's step; `last` is the caller's
 * copy of the mode, 0 at first. SoR2 (M2.3-user): after tick 1 (the cold
 * start), its stage word $FFFD0E, as the console's start stage does. SoR1:
 * its stage word $FFFF02 whenever its menu opens (mode $10), but not on the
 * way back from the options (mode $12). SoR3 (M4.1a): its stage word $FFFB04
 * and section word $FFFB02 whenever the menu's set-up (mode $18) starts, but
 * not on the way back from the options ($1E); 7 and 8 are the two last
 * stages, which have no section 0 (the game's stage select, $04B168).
 */
static inline void md_start_stage(uint8_t *wram, const uint8_t *rom, uint32_t size,
                                  unsigned frame, unsigned stage, unsigned *last) {
    if (stage < 1u || stage > 8u) return;
    const uint8_t index = (uint8_t)(stage - 1u);
    if (md_rom_is(rom, size, MD_CODE_SOR1)) {
        const unsigned mode = (unsigned)(wram[0xFF00u] << 8 | wram[0xFF01u]);
        if (mode == 0x10u && *last != 0x10u && *last != 0x12u) {
            wram[0xFF02u] = 0u;
            wram[0xFF03u] = index;
        }
        *last = mode;
    } else if (md_rom_is(rom, size, MD_CODE_SOR2)) {
        if (frame == 1u) {
            wram[0xFD0Eu] = 0u;
            wram[0xFD0Fu] = index;
        }
    } else if (md_hold_life_for(rom, size) == md_sor3_hold_life) {
        const unsigned mode = (unsigned)(wram[0xFB00u] << 8 | wram[0xFB01u]);
        if (mode == 0x18u && *last != 0x18u && *last != 0x1Eu) {
            wram[0xFB02u] = 0u;
            wram[0xFB03u] = index >= 6u ? 1u : 0u;
            wram[0xFB04u] = 0u;
            wram[0xFB05u] = index;
        }
        *last = mode;
    }
}

#endif
