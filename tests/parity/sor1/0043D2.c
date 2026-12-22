/*
 * $0043D2 sor1_player_edges: the player A0, the table A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 00 --set8 FFB811 00 --set8 FFB890 00 --set8 FFB891 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB894 00 --set8 FFB895 00
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 01 --set8 FFB811 21 --set8 FFB890 01 --set8 FFB891 21 --set8 FFB814 00 --set8 FFB815 02 --set8 FFB894 00 --set8 FFB895 02
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 02 --set8 FFB811 20 --set8 FFB890 02 --set8 FFB891 20 --set8 FFB814 00 --set8 FFB815 70 --set8 FFB894 00 --set8 FFB895 70
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 02 --set8 FFB811 21 --set8 FFB890 02 --set8 FFB891 21 --set8 FFB814 00 --set8 FFB815 71 --set8 FFB894 00 --set8 FFB895 71
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB890 04 --set8 FFB891 00 --set8 FFB814 00 --set8 FFB815 A1 --set8 FFB894 00 --set8 FFB895 A1
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB890 04 --set8 FFB891 00 --set8 FFB814 00 --set8 FFB815 01 --set8 FFB894 00 --set8 FFB895 01
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 01 --set8 FFFA73 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 00 --set8 FFB8B0 00 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB890 01 --set8 FFB891 20 --set8 FFB814 00 --set8 FFB815 A0 --set8 FFB894 00 --set8 FFB895 A0
 * @mutant s/+ 0x100))/+ 0xFF))/
 * @mutant s/, 2, front/, 1, front/
 * @mutant s/? 0xA0 : 0x70/? 0x70 : 0x70/
 * @mutant s/0xFFFA73u) == 0u/0xFFFA73u) <= 1u/
 * @mutant s/: 0x70;/: 0x6F;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_edges(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0043D2u, call, "sor1_player_edges", 0u)
