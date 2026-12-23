/*
 * $009E26 sor1_enemy_score: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD939 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD939 01 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD939 80 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD939 85 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD939 0A --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @mutant s/? 0xFFFF14u : 0xFFFF0Cu/? 0xFFFF0Cu : 0xFFFF14u/
 * @mutant s/entry \& 0x7Fu/entry \& 0x07u/
 * @mutant s/entry \& 0x7Fu/entry \& 0xFFu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_score(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x009E26u, call, "sor1_enemy_score", 0u)
