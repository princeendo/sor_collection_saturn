/*
 * $00B256 sor2_forward_special_max: Max's forward special (player state
 * $28 of kind 0), the player in A2, the dispatcher's D3.B (for $004CBE's
 * $0048E6). Its callers ($00B47A, $00B516) read no register it leaves;
 * work RAM and the port writes are compared. No recorded route runs it,
 * so the route forward-special-max (Max in Stage 1, A with Left or Right
 * held eight times, both facings) does; sweeps add the hit-stop, the
 * animation's end and frames around $11.
 *
 * @route forward-special-max
 * @every 1
 * @from 1900
 * @sweep FFFC22 0 0 --set8 4A 02 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 18 00 --set8 19 11 --max 64
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 18 00 --set8 19 12 --max 64
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 18 FF --set8 19 F0 --max 32
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 * @mutant s/OBJ_HEALTH) - 8u/OBJ_HEALTH) - 7u/
 * @mutant s/OBJ_FRAME) > 0x11)/OBJ_FRAME) > 0x10)/
 * @mutant s/OBJ_FRAME) > 0x11)/OBJ_FRAME) > 0x12)/
 * @mutant s/(int16_t)sor2_r16(self + OBJ_FRAME) > 0x11)/sor2_r16(self + OBJ_FRAME) > 0x11u)/
 * @mutant s/(uint16_t)(vx + 5u)/(uint16_t)(vx + 4u)/
 * @mutant s/(uint16_t)(vx - 5u)/(uint16_t)(vx - 4u)/
 * @mutant s/OBJ_FACING) \& 1u) != 0u ?/OBJ_FACING) \& 1u) == 0u ?/
 * @mutant s/    sor2_hit_test(self, d3);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_forward_special_max(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B256u, call, "sor2_forward_special_max", 2u)
