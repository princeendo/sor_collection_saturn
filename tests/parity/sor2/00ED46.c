/*
 * $00ED46 sor2_enemy_follow_throw: the enemy in A2 (the code of $00D356). Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @every 2
 * @join-every 1
 * @unreplayable
 * @mutant s/{ sor2_follow_throw(self); }/{ sor2_follow_throw_by_anim(self); }/
 * @mutant s/{ sor2_follow_throw(self); }/{ (void)self; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_follow_throw(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00ED46u, call, "sor2_enemy_follow_throw", 2u)
