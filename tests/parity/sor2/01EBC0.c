/*
 * $01EBC0 sor2_kind30_wait_last_pair: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM and the sound requests are
 * compared. Stage $0A's branch (sound $0232, whose driver run polls
 * the Z80 bus; it replays with device reads answered, D-118): no
 * capture is on that stage, so three sweeps set $FFFC44 to $0A. The
 * spawn records at $FFFCD2 and $FFFCD6 are in the cartridge; here
 * $FFFCD2 points at $1F4928 (section $0A) and $FFFCD6 at $1F4BB4 ($FF).
 * As captured, the record for section $0A holds the branch back; with
 * $FFFCD2 at $1F4910 (section 8) it is taken; with $FFFCD6 also at
 * $1F4928 it is held back by the other record. The first sweep found
 * the lift reading the records' byte from work RAM (fixed; the last two
 * mutants put that back).
 *
 * @every 1
 * @from 123720
 * @sweep FFFC22 0 0 --set8 FFFC44 00 --set8 FFFC45 0A
 * @sweep FFFC22 0 0 --set8 FFFC44 00 --set8 FFFC45 0A --set8 FFFCD2 00 --set8 FFFCD3 1F --set8 FFFCD4 49 --set8 FFFCD5 10
 * @sweep FFFC22 0 0 --set8 FFFC44 00 --set8 FFFC45 0A --set8 FFFCD2 00 --set8 FFFCD3 1F --set8 FFFCD4 49 --set8 FFFCD5 10 --set8 FFFCD6 00 --set8 FFFCD7 1F --set8 FFFCD8 49 --set8 FFFCD9 28
 * @mutant s/set_anim(self, 0x0032u);/set_anim(self, 0x0030u);/
 * @mutant s/== 2u) {/== 3u) {/
 * @mutant s/sor2_w8(END_FLAG, 0xFFu)/sor2_w8(END_FLAG, 0xFEu)/
 * @mutant s/OBJ_FLAGS_DE) | 0x10u)/OBJ_FLAGS_DE) | 0x20u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x001Au);/sor2_w16(self + OBJ_STATE, 0x001Cu);/
 * @mutant s/set_anim(self, 0x0034u);/set_anim(self, 0x0036u);/
 * @mutant s/sor2_sound_request(0x0232u);/sor2_sound_request(0x0233u);/
 * @mutant s/sor2_sound_request(0x0001u);/sor2_sound_request(0x0002u);/
 * @mutant s/\*sor2_data(sor2_r32(SPAWN_NEXT) + 1u, 1u)/sor2_r8(sor2_r32(SPAWN_NEXT) + 1u)/
 * @mutant s/\*sor2_data(sor2_r32(SPAWN_OTHER) + 1u, 1u)/sor2_r8(sor2_r32(SPAWN_OTHER) + 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_wait_last_pair(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EBC0u, call, "sor2_kind30_wait_last_pair", 2u)
