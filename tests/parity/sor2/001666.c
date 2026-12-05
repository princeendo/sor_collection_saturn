/*
 * $001666 sor2_clear_vram: no inputs; its callers read no register it
 * leaves. Work RAM (the palette buffer and its flag) and the port writes
 * and VDP status reads are compared. The sweep puts colours in the
 * buffer's first and last longs.
 *
 * @every 1
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFEC01 55 --set8 FFEC7F 55 --set8 FFFC4B 00
 * @mutant s/sor2_vram_fill(VRAM_START, 0x001Fu)/sor2_vram_fill(VRAM_START, 0x003Fu)/
 * @mutant s/VRAM_START = 0x40000000u/VRAM_START = 0x40000001u/
 * @mutant s/^    sor2_clear_window();$//
 * @mutant s/^    sor2_clear_sprites();$//
 * @mutant s/i < 32u/i < 31u/
 * @mutant s/sor2_w8(PALETTE_DIRTY, 0xFFu)/sor2_w8(PALETTE_DIRTY, 0x7Fu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_vram();
    return true;
}

SOR2_PARITY_ENTRY(0x001666u, call, "sor2_clear_vram", 0u)
