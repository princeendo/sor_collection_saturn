/*
 * $01CF2E sor2_twin_stride: kind $14 in A2 and the dispatcher's D3.B
 * (for $004FB2), from its state table (the pass reads no register it
 * leaves); work RAM is compared. The hit freeze ($01CFD0) has no mutant:
 * no capture is hit, and forcing +$49 bit 4 makes the reference write a
 * device.
 *
 * @from 16200
 * @every 1
 * @unreplayable
 * @sweep D2 0 4 --set8 D0 00 --set8 D1 01 --max 8
 * @sweep FFFC22 0 0 --set8 20 7F --max 4
 * @sweep FFFC22 0 0 --set8 20 80 --max 4
 * @mutant s/x < -0x50 || x > 0x190/x > 0x190/
 * @mutant s/x < -0x50 || x > 0x190/x < -0x50/
 * @mutant s/(void)sor2_twin_remove(sor2_r32(self + OBJ_PARTNER), a0);//
 * @mutant s/case 1u: step(self, 0x0002u, 0x0030u)/case 1u: step(self, 0x0003u, 0x0030u)/
 * @mutant s/case 2u: step(self, 0x0005u, 0x0032u)/case 2u: step(self, 0x0005u, 0x0034u)/
 * @mutant s/case 3u:/case 4u:/
 * @mutant s/default: step(self, 0x0005u, 0x0034u)/default: step(self, 0x0004u, 0x0034u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_twin_stride(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CF2Eu, call, "sor2_twin_stride", 2u)
