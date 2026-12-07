/*
 * $0201DA sor2_kind32_held_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626), which reads no register it leaves.
 *
 * @route 2p-ms-air
 * @from 125400
 * @every 1
 * @sweep C8 -1 1
 * @sweep FFFC22 0 0 --or8 48 80
 * @sweep FFFC22 0 0 --or8 48 80 --set8 FFEF0C 00 --set8 FFEF0D 04 --set8 FFEF0E 00 --set8 FFEF0F 4E --set8 FFF00C 00 --set8 FFF00D 04 --set8 FFF00E 00 --set8 FFF00F 4E
 * @sweep FFFC22 0 0 --or8 48 80 --set8 FFEF0C 00 --set8 FFEF0D 00 --set8 FFEF0E 00 --set8 FFEF0F 50 --set8 FFF00C 00 --set8 FFF00D 00 --set8 FFF00E 00 --set8 FFF00F 50
 * @sweep FFFC22 0 0 --set8 C8 00 --set8 FFEF00 00 --set8 FFEF01 1A --set8 FFF000 00 --set8 FFF001 1A --or8 FFEF49 20 --or8 FFF049 20
 * @mutant s/anim >= 0x4Eu/anim >= 0x50u/
 * @mutant s/kind == 0u \&\& anim >= 0x50u/kind == 0u \&\& anim >= 0x52u/
 * @mutant s/bits = 0x2Cu;/bits = 0x2Au;/
 * @mutant s/LOOSE_ANIMS = 0x02022Cu/LOOSE_ANIMS = 0x020234u/
 * @mutant s/HOLDER_THROWS = 0x1Au/HOLDER_THROWS = 0x1Cu/
 * @mutant s/(grip \& 0x80u) == 0u/grip != 0u/
 * @mutant s/OBJ_TIMER, 0x19u/OBJ_TIMER, 0x18u/
 * @mutant s/OBJ_FLAGS_49) \& 0x20u) == 0u/OBJ_FLAGS_49) \& 0x10u) == 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_held_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0201DAu, call, "sor2_kind32_held_state", 2u)
