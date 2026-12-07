/*
 * The story screens' strings on an export console (M2.2c): a
 * zero-terminated line written a character tile at a time.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

/*
 * @routine $0242A0
 *
 * Write the zero-terminated string at `str` (A0) from the VRAM address
 * `vram` (D0.W), each byte through $024456 at the next word ($+2). Its
 * callers ($0240B8, $0240FC; the Japanese console takes $024282 there)
 * return at once and read no register it leaves.
 */
void sor2_story_put_string(uint32_t str, uint16_t vram) {
    for (;;) {
        const uint8_t c = *sor2_data(str++, 1u);
        if (c == 0u) return;
        sor2_story_put_char(c, vram);
        vram = (uint16_t)(vram + 2u);
    }
}
