/*
 * $014CF0 sor2_kind12_throw_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014426 state $1E), which reads no register
 * it leaves; work RAM is compared. Sweeps: frame +$18 = 2 (it lets go of
 * the item while it still holds it), facing either way; the animation's
 * end (it stands).
 *
 * @every 1
 * @nohold-every 1
 * @sweep 18 0 0 --set8 1E 00 --set8 18 00 --set8 19 02
 * @sweep 18 0 0 --set8 1E 00 --set8 18 00 --set8 19 02 --or8 0F 01
 * @sweep 1E 0 0 --or8 1E 01
 * @mutant s/if (sor2_r16(self + OBJ_FRAME) != 2u) return;/if (sor2_r16(self + OBJ_FRAME) != 3u) return;/
 * @mutant s/0xFFF80000u/0xFFF00000u/
 * @mutant s/0x00000032u/0x00000030u/
 * @mutant s/0xFFBA0000u/0xFFBC0000u/
 * @mutant s/0xFFC60000u/0xFFC80000u/
 * @mutant s/set8(obj + OBJ_FACING, 0x01u);/set8(obj + OBJ_FACING, 0x00u);/
 * @mutant s/sor2_w16(obj + OBJ_STATE, 6u);/sor2_w16(obj + OBJ_STATE, 8u);/
 * @mutant s/THROW_SOUND = 0x0424u/THROW_SOUND = 0x0425u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_throw_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014CF0u, call, "sor2_kind12_throw_state", 2u)
