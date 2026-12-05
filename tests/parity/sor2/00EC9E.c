/*
 * $00EC9E sor2_enemy_follow_throw_by_anim: the enemy in A2 (the code of $00D132). Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * @mutant s/{ sor2_follow_throw_by_anim(self); }/{ sor2_follow_throw(self); }/
 * @mutant s/{ sor2_follow_throw_by_anim(self); }/{ (void)self; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_follow_throw_by_anim(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EC9Eu, call, "sor2_enemy_follow_throw_by_anim", 2u)
