/*
 * $01BC86 sor2_kind16_land_offset: the object in A2, from the item pass
 * ($010B40, table $01A976 state $26; the only call on the routes), which
 * reads no register it leaves; work RAM is compared. One capture, with
 * sweeps that move the offset and the flags.
 *
 * @route 1p-brawl
 * @every 1
 * @from 91900
 * @sweep 5A -3 3
 * @sweep FFFC22 0 0 --set8 49 FF --set8 5C 12
 * @mutant s/sor2_w32(self + OBJ_OFFSET_X, 0u);//
 * @mutant s/sor2_r32(self + OBJ_SHADOW_X) + dx/sor2_r32(self + OBJ_SHADOW_X) - dx/
 * @mutant s/~0x80u/~0x40u/
 * @mutant s/OBJ_TIMER_72, 0x14u/OBJ_TIMER_72, 0x15u/
 * @mutant s/OBJ_STATE, 0x28u/OBJ_STATE, 0x2Au/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_land_offset(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BC86u, call, "sor2_kind16_land_offset", 2u)
