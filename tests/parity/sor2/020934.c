/*
 * $020934 sor2_kind58_wait: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $0207F2 state $18), which reads no register it leaves.
 * The sound request $0451 is compared through work RAM and port writes.
 *
 * @from 40100
 * @every 1
 * @sweep FFFC22 -2 2 --set8 FFFC22 FB --set8 FFFC23 40 --max 16
 * @sweep C0 -1 1 --set8 C0 00 --set8 C1 00 --max 16
 * @mutant s/START_CAMERA_X = 0x04C0u/START_CAMERA_X = 0x04C1u/
 * @mutant s/SOUND_WAIT_BASE = 0xA0u/SOUND_WAIT_BASE = 0xA1u/
 * @mutant s/SLOT_CMD_START = 0x1Cu/SLOT_CMD_START = 0x1Du/
 * @mutant s/link << 5)/link << 4)/
 * @mutant s/SOUND = 0x0451u/SOUND = 0x0452u/
 * @mutant s/ANIM_START = 0x30u/ANIM_START = 0x32u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020934u, call, "sor2_kind58_wait", 2u)
