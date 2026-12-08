/*
 * $01339C sor2_kind26_hold_repeat_state: the enemy in A2, the
 * dispatcher's D3.B (for $004FB2). The dispatcher reads no register it
 * leaves; work RAM is compared.
 *
 * No recorded route runs state $28 (M2.2c-coverage): its writer, the end
 * of kind $26's hold ($013370 in $013306), ran on no route (1p-brawl
 * calls $013306 once, while it is hit). The captures are kind $26's jump
 * state ($0135F6, the same dispatcher and A2) replayed from $01339C
 * (@capture-at), the same captures as 0135F6.c. Every sweep sets the
 * state word to $28. The sweeps: not holding (+$49 0: free, then move
 * kind 5); holding at the animation's end with +$C3 1, 0 and 5; holding
 * before it at step 0 with the level +$DF 3 and 9, and step 1.
 *
 * @capture-at 0135F6
 * @from 60400
 * @every 2
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 00
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 20 --or8 1E 01 --set8 C3 01
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 20 --or8 1E 01 --set8 C3 00
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 20 --or8 1E 01 --set8 C3 05
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 20 --set8 1E 00 --set8 CE 00 --set8 CF 00 --set8 DF 03
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 20 --set8 1E 00 --set8 CE 00 --set8 CF 00 --set8 DF 09
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 28 --set8 49 20 --set8 1E 00 --set8 CE 00 --set8 CF 01
 * @mutant s/LEVEL_MAX = 7u,/LEVEL_MAX = 6u,/
 * @mutant s/(level + 5u) >> 1/(level + 4u) >> 1/
 * @mutant s/if (left <= 1u) {/if (left == 0u) {/
 * @mutant s/| 0x38u));/| 0x36u));/
 * @mutant s/sor2_w16(self + OBJ_CE, 1u);//
 * @mutant s/        sor2_enemy_move5(self);//
 * @mutant s/0x20u) == 0u) {/0x10u) == 0u) {/
 * @mutant s/        sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_hold_repeat_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01339Cu, call, "sor2_kind26_hold_repeat_state", 2u)
