/*
 * $001688 sor2_clear_sprites: no input, no result its caller reads. Work
 * RAM and the port writes are compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFEC82 55 --set8 FFEC83 AA
 * @mutant s/sor2_w32(SPRITE_BUFFER, 0u);/sor2_w16(SPRITE_BUFFER, 0u);/
 * @mutant s/VRAM_SPRITES = 0x54000003u/VRAM_SPRITES = 0x54000002u/
 * @mutant s/sor2_dev_write(0xC00000u, v, 4u)/sor2_dev_write(0xC00000u, v, 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_sprites();
    return true;
}

SOR2_PARITY_ENTRY(0x001688u, call, "sor2_clear_sprites", 0u)
