/*
 * $011518 sor1_tile_rows6_send: the tiles D1, the command D0. A2 is the data port, A3 the control port, D4 $800000.
 *
 * @sweep FFFF00 0 0  --setreg D1 D900 --setreg D0 6B800003
 * @mutant s/i < 6u; i++, command/i < 5u; i++, command/
 * @mutant s/command += 0x800000u/command += 0x400000u/
 * @mutant s/tile = sor1_tile_send2(tile);/(void)sor1_tile_send2(tile);/
 * @mutant s/(uint32_t)(int32_t)(int16_t)tiles/tiles/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tile_rows6_send((uint16_t)in->d[1], in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x011518u, call, "sor1_tile_rows6_send", 0u)
