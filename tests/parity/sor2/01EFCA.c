/*
 * $01EFCA sor2_kind48_throw_mid: kind $30 in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. Sounds
 * may read the Z80 bus in the driver; those captures replay like the
 * rest.
 *
 * @from 126000
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 00 --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 01 --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 08 --max 16
 * @sweep FFFC22 0 0 --or8 49 04 --max 8
 * @mutant s/0xFFD80000u, 0xFFD80000u, 0x003Eu/0xFFD80000u, 0xFFD00000u, 0x003Eu/
 * @mutant s/0xFFFF0000u, 0xFFFFu/0xFFFE0000u, 0xFFFFu/
 * @mutant s/0x0020u, 0x0028u, 0x0020u, 0x0018u/0x0020u, 0x0028u, 0x0020u, 0x0019u/
 * @mutant s/0x0024u, 0x001Cu);/0x0026u, 0x001Cu);/
 * @mutant s/sor2_w16(self + OBJ_COUNT, other_count);/sor2_w16(self + OBJ_COUNT, count);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_throw_mid(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EFCAu, call, "sor2_kind48_throw_mid", 2u)
