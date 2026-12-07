/*
 * $00E3B4 sor2_take_any_enemy_slot: no input. Its callers ($018C82,
 * $01CA04 and others) read C and A0, both compared; it restores D2.
 *
 * @every 1
 * @from 16000
 * @sweep FFF600 0 0 --or8 FFF600 01 --or8 FFF500 01 --or8 FFF400 01 --or8 FFF300 01 --or8 FFF200 01 --or8 FFF100 01
 * @sweep FFF600 0 0 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF69B 01 --set8 FFF65F 01
 * @sweep FFF600 0 0 --or8 FFF600 01 --or8 FFF500 01 --or8 FFF400 01 --or8 FFF300 01 --or8 FFF200 01 --set8 FFF100 00 --set8 FFF101 00
 * @mutant s/i < ENEMY_COUNT;/i < ENEMY_COUNT - 1u;/
 * @mutant s/sor2_w8(obj + 0x9Bu, 0u);//
 * @mutant s/sor2_w32(obj + 0x5Eu, 0u);//
 * @mutant s/sor2_w16(obj + OBJ_LINK, 0xFFFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    const sor2_slot_t r = sor2_take_any_enemy_slot();
    return r.found == ((ref->end.sr & 1u) == 0u) && r.obj == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x00E3B4u, call, "sor2_take_any_enemy_slot", 0u)
