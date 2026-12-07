/*
 * $017BF2 sor2_kind22_hold_17bf2: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $01751C states $1A and $1C), which reads no register it
 * leaves; work RAM is compared. The throw requests the sound $020F,
 * which reads the Z80 bus in the driver; those captures replay and are
 * compared since 2026-12-07. The sweeps bring the count +$D0 to its
 * end, with self's +$49 bit 5 clear (it lets go, $017E4E), and with
 * self holding the player at $FFEF00, which is held (the throw, where
 * the animation $30 set at the count's end is seen).
 *
 * @route 1p-grapple
 * @every 1
 * @from 122600
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 00
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 50 --set8 CE 12 --set8 CF 34
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --or8 FFEF49 10
 * @mutant s/OBJ_MOVE_D0) - 1u)/OBJ_MOVE_D0) - 2u)/
 * @mutant s/set8(self + OBJ_FLAGS_49, 0x80u);/(void)0;/
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x30u);/clr8(self + OBJ_FLAGS_49, 0x20u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant /^void sor2_kind22_hold_17bf2/,/^}/s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant /^void sor2_kind22_hold_17bf2/,/^}/s/set8(self + OBJ_FLAGS_DE, 0x01u);/set8(self + OBJ_FLAGS_DE, 0x02u);/
 * @mutant /^void sor2_kind22_hold_17bf2/,/^}/s/set8(held + OBJ_FLAGS_48, 0x80u);/set8(held + OBJ_FLAGS_48, 0x40u);/
 * @mutant /^void sor2_kind22_hold_17bf2/,/^}/s/sor2_w16(self + OBJ_STATE, 0x26u);/sor2_w16(self + OBJ_STATE, 0x28u);/
 * @mutant /^void sor2_kind22_hold_17bf2/,/^}/s/(uint8_t)(g \& ~0x10u)/(uint8_t)(g \& ~0x20u)/
 * @mutant s/SOUND_THROW = 0x020Fu/SOUND_THROW = 0x0210u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_hold_17bf2(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017BF2u, call, "sor2_kind22_hold_17bf2", 2u)
