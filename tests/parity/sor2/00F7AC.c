/*
 * $00F7AC sor2_enemy_pick_up_item: the enemy in A2, the item in A3. Its
 * callers read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @from 20800
 * @sweep 32 0 0 --set8 32 00
 * @sweep FFFC22 0 0 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F6 --set8 37 00
 * @sweep FFFC22 0 0 --setreg A3 FFFFF500 --or8 FFF532 02
 * @mutant s/(had \& 0x01u) != 0u/(had \& 0x02u) != 0u/
 * @mutant s/sor2_w16(old + OBJ_ANIM, 0x0004u);//
 * @mutant s/clr8(item + OBJ_FLAGS_32, 0x02u);//
 * @mutant s/sor2_r16(item + OBJ_KIND)/sor2_r16(item + OBJ_ANIM)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_pick_up_item(in->a[2], in->a[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00F7ACu, call, "sor2_enemy_pick_up_item", 2u)
