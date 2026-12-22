/*
 * $0162C4 sor1_player_apart: the object A0, the player A1, the place D0; D1, D3 and D5.
 *
 * @sweep FFFF00 0 0 --set8 FFD914 00 --set8 FFD915 20 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB809 00 --setreg A0 FFD900 --setreg A1 FFB800 --setreg D0 100
 * @sweep FFFF00 0 0 --set8 FFD914 00 --set8 FFD915 30 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 20 --set8 FFB809 02 --setreg A0 FFD900 --setreg A1 FFB800 --setreg D0 100
 * @sweep FFFF00 0 0 --set8 FFD914 00 --set8 FFD915 20 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFB809 00 --setreg A0 FFD900 --setreg A1 FFB800 --setreg D0 120
 * @sweep FFFF00 0 0 --set8 FFD914 00 --set8 FFD915 20 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB809 02 --setreg A0 FFD900 --setreg A1 FFB800 --setreg D0 120
 * @sweep FFFF00 0 0 --set8 FFD914 00 --set8 FFD915 20 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB809 02 --setreg A0 FFD900 --setreg A1 FFB800 --setreg D0 120
 * @sweep FFFF00 0 0 --set8 FFD914 00 --set8 FFD915 20 --set8 FFB810 01 --set8 FFB811 20 --set8 FFB814 00 --set8 FFB815 30 --set8 FFB809 00 --setreg A0 FFD900 --setreg A1 FFB800 --setreg D0 120
 * @mutant s/dx < 0 ? -dx : dx/dx/
 * @mutant s/dz < 0 ? -dz : dz/dz/
 * @mutant s/(dx >= 0) ==/(dx > 0) ==/
 * @mutant s/(dx >= 0) ==/(dx >= 0) !=/
 * @mutant s/player + 9u) \& 2u/player + 9u) \& 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t depth;
    bool facing;
    const uint16_t x = sor1_player_apart(in->a[0], in->a[1], (uint16_t)in->d[0], &depth, &facing);
    return x == (ref->end.d[1] & 0xFFFFu) && depth == (ref->end.d[3] & 0xFFFFu) && facing == ((ref->end.d[5] & 0xFFu) != 0u);
}

SOR1_PARITY_ENTRY(0x0162C4u, call, "sor1_player_apart", 0u)
