/*
 * $01EC96 sor2_kind30_last_wait_state: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM and the sound request are
 * compared. The sweeps take no player in play, and only self ($FFF600 in
 * every capture) left in use by clearing enemy slot 0 ($FFF100), with
 * the next spawn record for another section and, with section $FF, for
 * this one.
 *
 * @from 124790
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep FFFC22 0 0 --set8 FFF100 00 --set8 FFF101 00
 * @sweep FFFC22 0 0 --set8 FFF100 00 --set8 FFF101 00 --set8 FFFC45 FF
 * @mutant s/set_anim(self, 0x0032u);/set_anim(self, 0x0030u);/
 * @mutant s/(uint8_t)sor2_count_enemies() == 1u/(uint8_t)sor2_count_enemies() == 2u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x001Eu);/sor2_w16(self + OBJ_STATE, 0x001Cu);/
 * @mutant s/SOUND_LAST = 0x0001u/SOUND_LAST = 0x0002u/
 * @mutant s/| 0x10u));/| 0x20u));/
 * @mutant s/+ 1u, 1u) != section/+ 1u, 1u) == section/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_last_wait_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EC96u, call, "sor2_kind30_last_wait_state", 2u)
