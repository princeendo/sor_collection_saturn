/* Batch 17's seldom-run pieces. */
#include "sor3_b017.h"

SOR3_COLD_CODE

/* 16 bytes a stage ($FFFB04), a word for each of its parts ($FFFB02). */
SOR3_ADDR(k_start_places, 0x032BAE, 0x033E64, 0x032BAE);

/* @routine $032B8E
 * Where a part of a stage starts on the other way through the game ($FF88EE). 0 if it is not
 * that way; there the original gives nothing back, and no caller looks. */
uint16_t sor3_start_place(void) {
    if (sor3_r8(0xFF88EE) == 0u) return 0u;
    const uint16_t entry = (uint16_t)(16u * sor3_r16(0xFFFB04) + 2u * sor3_r16(0xFFFB02));
    return sor3_be16(sor3_data(SOR3_ED(k_start_places) + (uint32_t)(int32_t)(int16_t)entry, 2u));
}

/* @routine $035940
 * Put a block of 8 by 25 cells in front. */
void sor3_cells_35940(void) {
    for (uint32_t y = 0u; y < 25u; y++) {
        for (uint32_t x = 0u; x < 8u; x++) {
            const uint32_t at = 0xFF11DA + 0x40u * y + 2u * x;
            sor3_w16(at, sor3_r16(at) | 0x8000u);
        }
    }
}
