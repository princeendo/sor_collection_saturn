/*
 * $01F37C sor2_kind30_defeated_fall: the enemy in A2. It waits a frame
 * ($001A5E), so the replays run through the wait (@through-waits). The
 * dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared. The first frame (sound $020B, which takes the
 * Z80 bus) does not replay: its sounds, $FFFCC9 and $00E752 are unchecked.
 *
 * @through-waits
 * @every 1
 * @unreplayable
 * @from 128410
 * @mutant s/sor2_w16(self + OBJ_SPRITE_6C, 0x1509u);/sor2_w16(self + OBJ_SPRITE_6C, 0x1508u);/
 * @mutant s/v + 0x00002000u/v + 0x00001000u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0008u);/sor2_w16(self + OBJ_STATE, 0x000Au);/
 * @mutant s/(uint16_t)(x - step) : (uint16_t)(x + step)/(uint16_t)(x + step) : (uint16_t)(x - step)/
 * @mutant s/if (wait != 0u) {/if (wait > 1u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_defeated_fall(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F37Cu, call, "sor2_kind30_defeated_fall", 2u)
