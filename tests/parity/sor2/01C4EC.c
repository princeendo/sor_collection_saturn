/*
 * $01C4EC sor2_enemy_take_knife: the enemy in A2. Its caller reads no
 * register or flag it leaves; work RAM is compared.
 *
 * @every 1
 * @from 18400
 * @sweep 0E 0 1
 * @mutant s/take(self, 0x003Eu, 0x022Eu)/take(self, 0x003Eu, 0x022Fu)/
 * @mutant s/sor2_w16(obj + OBJ_BOX_66, 0x0018u);/sor2_w16(obj + OBJ_BOX_66, 0x0008u);/
 * @mutant s/set8(obj + OBJ_FLAGS_32, 0x80u);//
 * @mutant s/sor2_w16(self + OBJ_HELD, kind);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_take_knife(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C4ECu, call, "sor2_enemy_take_knife", 2u)
