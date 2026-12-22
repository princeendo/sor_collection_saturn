/*
 * $006AA6 sor1_stage_flags: the object A0. No result.
 *
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 04
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 05
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF03 0 0 --set8 FFFF02 00 --set8 FFFF03 07
 * @mutant s/0x006AB4u + sor1_r16(0xFFFF02u)/0x006AB4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_stage_flags(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006AA6u, call, "sor1_stage_flags", 0u)
