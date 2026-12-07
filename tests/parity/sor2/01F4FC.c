/*
 * $01F4FC sor2_kind30_knocked_down_state: the enemy in A2, from the
 * enemy dispatcher ($00DDE6, table $01E674 state $0A), which reads no
 * register it leaves. Its tails $00E964 and $01F37C are their lifted
 * functions. The sweeps hit it down for exactly its life, with a bar
 * left and without.
 *
 * @from 126400
 * @every 2
 * @sweep FFFC22 0 0 --or8 48 80 --set8 80 00 --set8 81 10 --set8 8E 00 --set8 8F 10 --set8 82 00 --set8 83 01
 * @sweep FFFC22 0 0 --or8 48 80 --set8 80 00 --set8 81 10 --set8 8E 00 --set8 8F 10 --set8 82 00 --set8 83 00
 * @mutant s/OBJ_FLAGS_48) \& 0x80u) != 0u/OBJ_FLAGS_48) \& 0x40u) != 0u/
 * @mutant s/if (life <= damage)/if (life < damage)/
 * @mutant s/LIFE_BAR = 0x68u/LIFE_BAR = 0x60u/
 * @mutant s/OBJ_BAR_90, 0x000Cu)/OBJ_BAR_90, 0x000Du)/
 * @mutant s/OBJ_LIVES) == 0u) {/OBJ_LIVES) == 1u) {/
 * @mutant s/STATE_DEFEATED_FALL = 0x06u/STATE_DEFEATED_FALL = 0x08u/
 * @mutant s/        sor2_w16(self + OBJ_DAMAGE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_knocked_down_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F4FCu, call, "sor2_kind30_knocked_down_state", 2u)
