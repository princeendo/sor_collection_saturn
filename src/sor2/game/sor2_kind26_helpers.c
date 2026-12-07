/*
 * Kind $26 enemies (state table $012948, Stage 4 on): helpers its state
 * handlers share (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    STAGE = 0xFFFFFC42u, /* word */
    SOUND_A = 0x0450u,
    SOUND_B = 0x074Fu,
};

/*
 * @routine $01377A
 *
 * `num` / `den` (D4.W / D5.W, unsigned) as a 16.16 fraction: the whole
 * quotient in the high word, the remainder's fraction (remainder * $10000
 * / den) in the low word; with den 0, num. The same code as $0127C2. Its
 * callers ($01363A, $013650) read D4 alone.
 */
uint32_t sor2_kind26_ratio(uint16_t num, uint16_t den) {
    if (den == 0u) return num;
    const uint32_t whole = (uint32_t)num / den;
    const uint32_t rem = (uint32_t)num % den;
    return whole << 16 | (uint16_t)((rem << 16) / den);
}

/*
 * @routine $013A34
 *
 * With the stage word $FFFC42 = 6 only: sounds $0450 and $074F. Its callers
 * ($012CEE, $012D00, $0135B4, $01396C) read no register it leaves.
 */
void sor2_kind26_stage6_sounds(void) {
    if (sor2_r16(STAGE) != 6u) return;
    sor2_sound_request(SOUND_A);
    sor2_sound_request(SOUND_B);
}
