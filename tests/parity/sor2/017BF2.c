/*
 * $017BF2 sor2_kind22_hold_17bf2: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01751C states $1A and $1C), which reads no register it
 * leaves; work RAM is compared. The throw requests the sound $020F,
 * which takes the Z80 bus in the driver: those replays do not finish
 * (@unreplayable), so the throw's own writes have no check here. The
 * sweeps bring the count +$D0 to its end, with self's +$49 bit 5 clear
 * (it lets go, $017E4E). The animation $30 set at the count's end is
 * seen only on the throw path (letting go sets animation 0), so it has
 * no mutant.
 *
 * @route 1p-grapple
 * @every 1
 * @from 122600
 * @unreplayable
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 00
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 50 --set8 CE 12 --set8 CF 34
 * @mutant s/OBJ_MOVE_D0) - 1u)/OBJ_MOVE_D0) - 2u)/
 * @mutant s/set8(self + OBJ_FLAGS_49, 0x80u);/(void)0;/
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x30u);/clr8(self + OBJ_FLAGS_49, 0x20u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_hold_17bf2(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017BF2u, call, "sor2_kind22_hold_17bf2", 2u)
