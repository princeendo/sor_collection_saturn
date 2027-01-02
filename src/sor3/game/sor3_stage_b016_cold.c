/* Batch 16's seldom-run pieces. */
#include "sor3_b016.h"

SOR3_COLD_CODE

/* @routine $03144C
 * Keep the palette, and make it white. */
void sor3_palette_white(void) {
    for (uint32_t i = 0u; i < 0x80u; i += 4u) {
        sor3_w32(0xFFFA80 + i, sor3_r32(0xFFFA00 + i));
        sor3_w32(0xFFFA00 + i, 0x0EEEu << 16 | 0x0EEEu);
    }
}

/* @routine $031B86
 * Add the bits of a block of words to a map's cells. */
void sor3_map_or(uint32_t from, uint32_t to, uint16_t width, uint16_t height) {
    const uint32_t cells = width + 1u;
    for (uint32_t y = 0u; y <= height; y++) {
        const uint8_t *const line = sor3_data(from + y * 2u * cells, 2u * cells);
        for (uint32_t x = 0u; x < cells; x++) {
            const uint32_t at = to + y * 0x40u + 2u * x;
            sor3_w16(at, sor3_r16(at) | sor3_be16(line + 2u * x));
        }
    }
}

/* By the stage ($FFFB04): how far from the table's start its words are. The second is for the other way
 * through the game ($FF88EE). */
SOR3_ADDR(k_steps, 0x031E34, 0x0330EA, 0x031E34);
SOR3_ADDR(k_steps_other, 0x032244, 0x0334FA, 0x032244);

/* @routine $031DCC
 * The word for the stage, its part ($FFFB02) and the step in it ($FF881B); whether it is the last. */
void sor3_stage_step_word(void) {
    const uint32_t table = sor3_r8(0xFF88EE) == 0u ? SOR3_ED(k_steps) : SOR3_ED(k_steps_other);
    const int16_t stage = (int16_t)(uint16_t)(2u * sor3_r16(0xFFFB04));
    const int16_t part = (int16_t)(uint16_t)(sor3_r16(0xFFFB02) << 4);
    uint32_t at = table + (uint32_t)(int32_t)stage;
    at = table + (uint32_t)((int16_t)sor3_be16(sor3_data(at, 2u)) + part + 2 * sor3_r8(0xFF881B));
    const uint8_t *const word = sor3_data(at, 4u);
    sor3_w16(0xFF8864, sor3_be16(word));
    if (sor3_be16(word + 2) == 0xFFFFu) sor3_w8(0xFF881F, 1u);
}
