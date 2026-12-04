/*
 * $00E410 sor2_take_enemy_slot: no input. Its caller ($00E08C) reads C
 * and A0, both compared; it restores D2.
 *
 * @every 21
 * @sweep FFF600 0 0 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF69B 01
 * @sweep FFF500 0 0 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF500 00 --set8 FFF501 00 --set8 FFF59B 01
 * @sweep FFF500 0 0 --set8 FFF000 00 --set8 FFF001 00 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF500 00 --set8 FFF501 00
 * @sweep FFF600 0 0 --or8 FFF600 01 --or8 FFF500 01 --or8 FFF400 01 --or8 FFF300 01 --or8 FFF200 01 --or8 FFF100 01
 * @mutant s/if (!sor2_player1_in_play() || !sor2_player2_in_play()) obj = ENEMY_SECOND;//
 * @mutant s/obj >= ENEMY_LAST; obj/obj > ENEMY_LAST; obj/
 * @mutant s/sor2_w8(obj + 0x9Bu, 0u);//
 * @mutant s/sor2_w32(obj + 0x5Eu, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    const sor2_slot_t r = sor2_take_enemy_slot();
    return r.found == ((ref->end.sr & 1u) == 0u) && r.obj == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x00E410u, call, "sor2_take_enemy_slot", 0u)
