/*
 * $01E476 sor2_kind2c_held_behind_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @route 1p-brawl
 * @from 139200
 * @every 1
 * @sweep FFFC22 0 0 --set8 48 00 --set8 4A 00 --set8 DF 02 --set8 C8 00 --set8 FFEF00 00 --set8 FFEF01 1C --or8 FFEF49 20 --set8 FFF000 00 --set8 FFF001 1C --or8 FFF049 20
 * @mutant s/STATE_HELD_BEHIND = 0x12u/STATE_HELD_BEHIND = 0x16u/
 * @mutant s/BEHIND_ANIMS = 0x01E4A0u/BEHIND_ANIMS = 0x01E44Au/
 * @mutant s/HOLDER_THROW = 0x1Cu/HOLDER_THROW = 0x1Eu/
 * @mutant s/OBJ_BLOWS) >= 3u/OBJ_BLOWS) >= 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_held_behind_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E476u, call, "sor2_kind2c_held_behind_state", 2u)
