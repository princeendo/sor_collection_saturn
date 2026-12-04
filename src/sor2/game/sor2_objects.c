/*
 * Small per-frame object passes (M2.2b).
 */
#include "sor2_game.h"

enum {
    ENEMIES = 0xFFFFF100u,       /* six objects, $100 apart */
    ENEMY_COUNT = 6u,
    ENEMY_SIZE = 0x100u,
    TIMER = 0xFFFFFC4Cu,         /* byte */
    TIMER_VALUE = 0xFFFFFC4Eu,   /* word */
    TIMER_TABLE = 0x007B44u,     /* words, in the cartridge beside the code */
    SMALL_REST = 0xFFFFFA60u,    /* thirteen small objects, $20 apart */
    SMALL_COUNT = 13u,
    SMALL_SIZE = 0x20u,
    OBJ_TYPE = 0x0Cu,
    OBJ_ANIM = 0x0Eu,            /* bit 0 the facing */
    OBJ_SHOWN = 0x1Eu,           /* bit 0: the animation's last frame was shown */
    TYPE_6C = 0x6Cu,
};

/*
 * @routine $00E508
 *
 * The number of the six objects at $FFF100 in use (word +$00 nonzero),
 * which its callers ($00DEF8, $00E042) read from D0. The other registers
 * it leaves (D2, A1) are not returned.
 */
uint16_t sor2_count_enemies(void) {
    uint16_t count = 0u;
    for (unsigned i = 0; i < ENEMY_COUNT; i++) {
        if (sor2_r16(ENEMIES + ENEMY_SIZE * i) != 0u) count++;
    }
    return count;
}

/*
 * @routine $007B20
 *
 * While the byte timer $FFFC4C is nonzero: $FFFC4E = the word at $007B44 +
 * (timer & $3E), the timer counts down, and each of the 13 small objects at
 * $FFFA60 of type $6C requests animation 2 (+$0E keeps its facing bit).
 * Once it is zero: $FFFC4E is cleared, and those objects that have shown
 * their animation's last frame (+$1E bit 0) request animation 0.
 */
void sor2_type6c_timer(void) {
    const uint8_t timer = sor2_r8(TIMER);
    const bool running = timer != 0u;
    if (running) {
        sor2_w16(TIMER_VALUE, sor2_be16(sor2_data(TIMER_TABLE + (timer & 0x3Eu), 2u)));
        sor2_w8(TIMER, (uint8_t)(timer - 1u));
    } else {
        sor2_w16(TIMER_VALUE, 0u);
    }
    for (unsigned i = 0; i < SMALL_COUNT; i++) {
        const uint32_t obj = SMALL_REST + SMALL_SIZE * i;
        if (sor2_r16(obj + OBJ_TYPE) != TYPE_6C) continue;
        if (!running && (sor2_r8(obj + OBJ_SHOWN) & 0x01u) == 0u) continue;
        sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | (running ? 2u : 0u)));
    }
}
