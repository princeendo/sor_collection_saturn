/*
 * $019656 sor1_plane_block: the plane A1, the map A2, X D0, Y D1, the map size D4 and D5, the row D6; the block A5, the cell D2.
 *
 * @sweep FFFF00 0 0  --setreg D0 FFF0
 * @sweep FFFF00 0 0  --setreg D6 3
 * @sweep FFFF00 0 0  --setreg A1 FFE100
 * @sweep FFFF00 0 0  --setreg D0 7000 --setreg D1 7000
 * @sweep FFFF00 0 0  --setreg D0 7A40 --setreg D1 7A40
 * @mutant s/0x4000u : 0x6000u/0x6000u : 0x4000u/
 * @mutant s/(uint32_t)row \* 16u/(uint32_t)row * 0u/
 * @mutant s/(down << 4)/(down << 3)/
 * @mutant s/y % height/y/
 * @mutant s/x % width/x/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t place;
    const uint32_t block = sor1_plane_block(in->a[1], in->a[2], (int16_t)in->d[0], (int16_t)in->d[1], (int16_t)in->d[4],
                                            (int16_t)in->d[5], (uint16_t)in->d[6], &place);
    return (block & 0xFFFFFFu) == (ref->end.a[5] & 0xFFFFFFu) && place == (ref->end.d[2] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x019656u, call, "sor1_plane_block", 0u)
