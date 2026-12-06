/*
 * SoR2 native game logic: every enemy knocked down at once (the special
 * attack's flag $FFFC4D, which $00DD8A tests).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: the facing */
    OBJ_LINK = 0x1Fu,      /* signed byte: the first slot of its chain */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_FLAGS_48 = 0x48u,
    OBJ_FLAGS_49 = 0x49u,  /* bit 4 held, 5 holding, 6, 7 in play */
    OBJ_HOLDING = 0x86u,   /* long */
    OBJ_HELD_BY = 0x8Au,   /* long */
    OBJ_92 = 0x92u,        /* word */
    OBJ_9B = 0x9Bu,        /* bit 0: not knocked down so */
    OBJ_DE = 0xDEu,        /* bit 0: not knocked down so */
    ENEMIES = 0xFFFFF100u, /* six objects, $100 apart */
};

static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @routine $00E526
 *
 * Knock down every enemy object at $FFF100 in play (state not 0) that
 * has neither +$DE bit 0 nor +$9B bit 0 and whose state is below 6 or
 * above $14: its slot chain freed when +$1F > 0 ($00570A); held (+$49 bit
 * 4), the bit is cleared and the holder +$8A lets go (its bit 5); holding
 * (bit 5), cleared and the held +$86 freed (its bit 4); animation | $14,
 * +$48 bit 0 and +$49 bits 6 and 7 cleared, state $0A, +$92 = 2, Y speed
 * $FFFD0000. Its caller $00DD96 reads no register it leaves (A2, D0,
 * D2, A0).
 */
void sor2_enemies_knock_all(void) {
    for (uint32_t obj = ENEMIES; obj < ENEMIES + 6u * 0x100u; obj += 0x100u) {
        const uint16_t state = sor2_r16(obj + OBJ_STATE);
        if (state == 0u) continue;
        if ((sor2_r8(obj + OBJ_DE) & 0x01u) != 0u) continue;
        if ((sor2_r8(obj + OBJ_9B) & 0x01u) != 0u) continue;
        if (state >= 6u && state <= 0x14u) continue;
        if ((int8_t)sor2_r8(obj + OBJ_LINK) > 0) sor2_free_slot_chain(obj);
        if ((sor2_r8(obj + OBJ_FLAGS_49) & 0x10u) != 0u) {
            clear8(obj + OBJ_FLAGS_49, 0x10u);
            clear8(sor2_r32(obj + OBJ_HELD_BY) + OBJ_FLAGS_49, 0x20u);
        }
        if ((sor2_r8(obj + OBJ_FLAGS_49) & 0x20u) != 0u) {
            clear8(obj + OBJ_FLAGS_49, 0x20u);
            clear8(sor2_r32(obj + OBJ_HOLDING) + OBJ_FLAGS_49, 0x10u);
        }
        sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | 0x14u));
        clear8(obj + OBJ_FLAGS_48, 0x01u);
        clear8(obj + OBJ_FLAGS_49, 0x40u);
        clear8(obj + OBJ_FLAGS_49, 0x80u);
        sor2_w16(obj + OBJ_STATE, 0x0Au);
        sor2_w16(obj + OBJ_92, 2u);
        sor2_w32(obj + OBJ_SPEED_Y, 0xFFFD0000u);
    }
}
