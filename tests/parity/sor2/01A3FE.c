/*
 * $01A3FE sor2_kind20_slow_rise_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0199C0 state $22), which reads no register
 * it leaves; work RAM is compared.
 *
 * No recorded route runs state $22 (M2.2c-coverage). Reachability is
 * unproven: kind $20's code ($0199C0-$01A930) writes no state $22 (no
 * MOVE.W, ADDQ, ADDI or MOVE.W Dn to +$00), no code sets kind $20 by
 * MOVE.W #$20 to +$0C, and the other MOVE.W #$22 writes through A0/A1
 * ($01BB48, $01BF38, $017058, $0170BC) go to new item or effect slots; a
 * write through a table or a place record is not ruled out. The
 * captures are kind $20's knocked-down state ($01A0C6, the same
 * dispatcher and A2) replayed from $01A3FE (@capture-at), the same
 * captures as 01A0C6.c. Every sweep sets state $22. The sweeps: +$2E far
 * below 0 (it keeps rising), $FFFFC000 (it turns to 0 and stands) and
 * $FFFFFF00 (turns positive), each with +$D0 and +$CE not 0.
 *
 * @capture-at 01A0C6
 * @every 2
 * @from 25000
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 22 --set8 2E FF --set8 2F F0
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 22 --set8 2E FF --set8 2F FF --set8 30 C0 --set8 31 00 --set8 CE 00 --set8 CF 03 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 22 --set8 2E FF --set8 2F FF --set8 30 FF --set8 31 00 --set8 CE 00 --set8 CF 03 --set8 D0 00 --set8 D1 05
 * @mutant s/RISE_GRAVITY = 0x4000u,/RISE_GRAVITY = 0x2000u,/
 * @mutant s/if ((next \& 0x80000000u) != 0u) return;/if ((vz \& 0x80000000u) != 0u) return;/
 * @mutant s/sor2_r32(self + OBJ_HEIGHT) + vz/sor2_r32(self + OBJ_HEIGHT) - vz/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 0u);//
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 * @mutant s/OBJ_ANIM) \& 0x01u)/OBJ_ANIM) \& 0xFFFFu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_slow_rise_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A3FEu, call, "sor2_kind20_slow_rise_state", 2u)
