/*
 * $022AFE sor2_story_animate_tile: no register inputs; its caller
 * ($023584) reads no register. Work RAM and the VDP port writes are
 * compared.
 *
 * @every 2
 * @mutant s/TILE_VRAM = 0x75000000u/TILE_VRAM = 0x74000000u/
 * @mutant s/TILE_WORDS = 16u/TILE_WORDS = 15u/
 * @mutant s/sor2_w32(TILE_LIST, list + 2u);/sor2_w32(TILE_LIST, list + 4u);/
 * @mutant s/if ((int16_t)left <= 0)/if ((int16_t)left < 0)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_animate_tile();
    return true;
}

SOR2_PARITY_ENTRY(0x022AFEu, call, "sor2_story_animate_tile", 0u)
