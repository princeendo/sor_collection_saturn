/*
 * $01CCEE sor2_kind14_cross: the enemy in A2, the dispatcher's D3.B. The
 * dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared. The split ($01CD36) plays sound $0214, which
 * polls the Z80 bus in the driver; it replays like the rest, so the
 * split and leap has mutants here, and a sweep moves the X across the
 * range $50-$F0 ($01D050's own work is checked through its spec).
 *
 * @every 1
 * @from 18950
 * @sweep 20 -160 160 --step 8 --max 16
 * @mutant s/x >= 0x0050 \&\& x <= 0x00F0/x >= 0x0030 \&\& x <= 0x00F0/
 * @mutant s/x >= 0x0050 \&\& x <= 0x00F0/x >= 0x0050 \&\& x <= 0x0110/
 * @mutant s/faces_left(self) ? v : 0u - v/v/
 * @mutant s/    sor2_twin_hit_test(self, d3);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0034u);/sor2_w16(self + OBJ_STATE, 0x0036u);/
 * @mutant /^static void split_and_leap/,/^}/s/set_anim(self, 0x0004u);/set_anim(self, 0x0006u);/
 * @mutant /^static void split_and_leap/,/^}/s/sor2_sound_request(SOUND_SPLIT);/sor2_sound_request(0x0215u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Z, 0xFFFD0000u);/sor2_w32(self + OBJ_SPEED_Z, 0xFFFE0000u);/
 * @mutant s/if (!faces_left(self)) sor2_w32/if (faces_left(self)) sor2_w32/
 * @mutant /^static void split_and_leap/,/^}/s/sor2_kind14_split_twin(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_cross(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CCEEu, call, "sor2_kind14_cross", 2u)
