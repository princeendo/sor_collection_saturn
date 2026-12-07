/*
 * $01F0FE sor2_kind48_throw: kind $30 in A2, the throw's X and Y offsets
 * in D0 and D1 and its animation in D5.W. Its callers read no register
 * it leaves; work RAM is compared. Sound $0444 may read the Z80 bus in
 * the driver; those captures replay like the rest, and the sound has a
 * mutant.
 *
 * @from 126000
 * @every 1
 * @sweep C2 -12 -1 --max 8
 * @mutant s/\& 7u) != 0u) return;/\& 3u) != 0u) return;/
 * @mutant s/(turn + 0x24u)/(turn + 0x23u)/
 * @mutant s/SPEED_2A_TABLE + at), 1u) << 14/SPEED_2A_TABLE + at), 1u) << 15/
 * @mutant s/SPEED_2E_TABLE + at), 1u) << 14/SPEED_2E_TABLE + at), 1u) << 13/
 * @mutant s/const int32_t at = (int16_t)i;/const int32_t at = (int16_t)turn;/
 * @mutant s/sor2_kind30_throw_setup(s.obj, self, dx, dy, anim);/sor2_kind30_throw_setup(s.obj, self, dy, dx, anim);/
 * @mutant s/SOUND_THROW = 0x0444u/SOUND_THROW = 0x0445u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_throw(in->a[2], in->d[0], in->d[1], (uint16_t)in->d[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F0FEu, call, "sor2_kind48_throw", 2u)
