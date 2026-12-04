/*
 * $00E44C sor2_take_last_enemy_slot: no input. Its caller ($00E082) reads
 * C and A0, both compared.
 *
 * @every 1
 * @mutant s/if (sor2_r16(ENEMY_LAST + OBJ_STATE) != 0u)/if (sor2_r8(ENEMY_LAST + OBJ_STATE) != 0u)/
 * @mutant s/    init_enemy(ENEMY_LAST);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    const sor2_slot_t r = sor2_take_last_enemy_slot();
    return r.found == ((ref->end.sr & 1u) == 0u) && r.obj == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x00E44Cu, call, "sor2_take_last_enemy_slot", 0u)
