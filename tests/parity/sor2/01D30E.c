/*
 * $01D30E sor2_kind14_shoot_state: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM and the shot's sound requests are
 * compared. The sweeps take +$1E bit 0, the shot's frame with the
 * wrong tick, and the shot's tick on frame 1. The shot ($01D34E, its
 * own spec) ends in sound requests $0220 and $043D, which read the Z80
 * bus in the driver; those captures replay and are compared since
 * 2026-12-07.
 *
 * @from 72790
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01
 * @sweep 18 0 0 --set8 18 00 --set8 19 02 --set8 16 00 --set8 17 02 --set8 1E 00
 * @sweep 18 0 0 --set8 18 00 --set8 19 01 --set8 16 00 --set8 17 01 --set8 1E 00
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x002Eu);/sor2_w16(self + OBJ_STATE, 0x002Cu);/
 * @mutant s/sor2_r32(self + OBJ_Y) + 0x00100000u/sor2_r32(self + OBJ_Y) + 0x00080000u/
 * @mutant s/sor2_r16(self + OBJ_FRAME) == 2u/sor2_r16(self + OBJ_FRAME) == 1u/
 * @mutant s/sor2_r16(self + OBJ_ANIM_TICK) == 1u/sor2_r16(self + OBJ_ANIM_TICK) == 2u/
 * @mutant s/(sor2_r16(self + OBJ_ANIM) \& 0x0001u)/(sor2_r16(self + OBJ_ANIM) \& 0x0003u)/
 * @mutant s/(uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u)/(uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x20u)/
 * @mutant s/^        sor2_kind14_spawn_shot(self);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_shoot_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D30Eu, call, "sor2_kind14_shoot_state", 2u)
