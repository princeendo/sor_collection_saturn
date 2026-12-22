/*
 * $0043AA sor1_players_edges: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 12 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFFA1A 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @mutant s/mode < 0x14u/mode < 0x16u/
 * @mutant s/mode < 0x14u/mode < 0x12u/
 * @mutant s/mode >= 0x18u/mode >= 0x1Au/
 * @mutant s/mode >= 0x18u/mode >= 0x16u/
 * @mutant s/0xFFFA1Au) != 0u/0xFFFA1Au) > 1u/
 * @mutant s/player_edges(0xFFB800u/player_edges(0xFFB880u/
 * @mutant s/player_edges(0xFFB880u/player_edges(0xFFB800u/
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 02 --set8 FFB8B0 02 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 0E --set8 FFB8B0 0E --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 14 --set8 FFB8B0 14 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFFA1A 00 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB830 40 --set8 FFB8B0 40 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00
 * @mutant s/0xFFB800u, 0x0045D4u/0xFFB800u, 0x0045F4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_players_edges();
    return true;
}

SOR1_PARITY_ENTRY(0x0043AAu, call, "sor1_players_edges", 0u)
