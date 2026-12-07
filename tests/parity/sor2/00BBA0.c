/*
 * $00BBA0 sor2_player_knocked_out: the player in A2 (state 6), from the
 * player dispatchers, which read no register it leaves; work RAM is
 * compared. Its knock-out sound is a $02xx request, which reads the Z80
 * bus in the driver; those captures replay and are compared (2026-12-07).
 * Sweeps: the wait +$4A; the first fall on the ground with the knock-back
 * speed +$92 over a range; still falling (height above); lying down
 * (+$48 bit 2, height 0), which makes the kind's knock-out sound
 * ($00BC78), for each kind (0-6).
 *
 * @every 1
 * @nohold-every 4
 * @sweep 4A 0 0 --set8 4A 02
 * @sweep 92 -64 64 --step 32 --set8 4A 00 --set8 48 00 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 00
 * @sweep 5E -2 -1 --set8 4A 00 --or8 48 04 --set8 5E 00 --set8 5F 00
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 4A 00 --or8 48 04 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00
 * @mutant s/sor2_w8(self + OBJ_4A, (uint8_t)(wait - 1u));/sor2_w8(self + OBJ_4A, (uint8_t)(wait - 2u));/
 * @mutant s/set_anim(self, 0x16u);/set_anim(self, 0x14u);/
 * @mutant s/0xFFFE4000u/0xFFFE8000u/
 * @mutant s/(int16_t)sor2_r16(self + OBJ_92) >> 1/(int16_t)sor2_r16(self + OBJ_92) >> 2/
 * @mutant s/sor2_w16(self + OBJ_3A, 0x3Cu);/sor2_w16(self + OBJ_3A, 0x3Du);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 8u);/sor2_w16(self + OBJ_STATE, 9u);/
 * @mutant s/if ((int32_t)sor2_r32(self + OBJ_HEIGHT) < 0) {/if (0) {/
 * @mutant s/KO_SOUNDS = 0x00BC78u/KO_SOUNDS = 0x00BC7Au/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_knocked_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00BBA0u, call, "sor2_player_knocked_out", 2u)
