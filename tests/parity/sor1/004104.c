/*
 * $004104 sor1_player_clear: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 2 FF --set8 3 FF --set8 34 FF --set8 40 FF --set8 41 FF --set8 42 FF --set8 43 FF --set8 44 FF --set8 45 FF --set8 46 FF --set8 47 FF --set8 48 FF --set8 4A FF --set8 4B FF --set8 4C FF --set8 4D FF --set8 4E FF --set8 4F FF --set8 58 FF --set8 59 FF --set8 5A FF --set8 5B FF --set8 5C FF --set8 5D FF
 * @sweep FFFF00 0 0 --set8 61 FF --set8 62 FF --set8 63 FF --set8 7C FF --set8 7D FF --set8 7E FF --set8 7F FF --set8 4B 0D --set8 59 C7
 * @mutant s/player + 2u, 0u/player + 2u, 1u/
 * @mutant s/player + 0x34u, 0u/player + 0x34u, 1u/
 * @mutant s/player + 0x40u, 0u/player + 0x40u, 1u/
 * @mutant s/player + 0x44u, 0u/player + 0x44u, 1u/
 * @mutant s/player + 0x48u, 0u/player + 0x48u, 1u/
 * @mutant s/player + 0x4Au, 0u/player + 0x4Au, 1u/
 * @mutant s/player + 0x4Cu, 0u/player + 0x4Cu, 1u/
 * @mutant s/player + 0x58u, 0u/player + 0x58u, 1u/
 * @mutant s/player + 0x5Au, 0u/player + 0x5Au, 1u/
 * @mutant s/player + 0x61u, 0u/player + 0x61u, 1u/
 * @mutant s/player + 0x62u, 0u/player + 0x62u, 1u/
 * @mutant s/player + 0x7Cu, 0u/player + 0x7Cu, 1u/
 * @mutant s/& 0xF3u/\& 0xFFu/
 * @mutant s/& 0xF3u/\& 0xF0u/
 * @mutant s/& 0x38u/\& 0x3Fu/
 * @mutant s/& 0x38u/\& 0x30u/
 * @mutant s/    sor1_player_boxes(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_clear(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004104u, call, "sor1_player_clear", 0u)
