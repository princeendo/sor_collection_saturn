/*
 * $017132 sor2_kind18_fire_run_state: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM and the flame's sound requests
 * are compared. The sweeps take the count's end (also with +$CE 3), the
 * attack, and the shadow X (+$20) at -$100 and $7FFF (clamped to -$40
 * and $1000). The hit test's D3 (the area move's edge flag) differs from
 * 0 only at a plain wall (row flags bit 2) that does not clamp, which no
 * capture reaches: that is not checked here.
 * A hit's reaction makes a sound request that takes the Z80 bus in the
 * driver: those captures do not replay (@unreplayable).
 *
 * @from 52500
 * @every 1
 * @unreplayable
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 00 --set8 CE 00 --set8 CF 03
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 6C
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 6D
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 20
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 20 --set8 20 FF --set8 21 00
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 20 --set8 20 7F --set8 21 FF
 * @mutant s/if ((left \& 0x8000u) == 0u) {/if (left != 0u \&\& (left \& 0x8000u) == 0u) {/
 * @mutant s/< ATTACK_BELOW)/<= ATTACK_BELOW)/
 * @mutant s/if (area.clamped == 0u) {/if (1) {/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0002u);/sor2_w16(self + OBJ_STATE, 0x0004u);/
 * @mutant s/sor2_w16(self + OBJ_MOVE_CE, 0u);//
 * @mutant s/sor2_r32(self + OBJ_SPEED_2E)/sor2_r32(self + OBJ_SPEED_2A)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind18_fire_run_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017132u, call, "sor2_kind18_fire_run_state", 2u)
