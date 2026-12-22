/*
 * $003886 sor1_fall_limit: the object A0. No result.
 *
 * @sweep FFB824 0 0 --set8 FFB824 00 --set8 FFB825 0C --set8 FFB8A4 00 --set8 FFB8A5 0C --set8 FFB826 00 --set8 FFB827 01 --set8 FFB8A6 00 --set8 FFB8A7 01
 * @sweep FFB824 0 0 --set8 FFB824 FF --set8 FFB8A4 FF
 * @mutant s/>= 0xC0000/>= 0xC0002/
 * @mutant s/(int32_t)sor1_r32/sor1_r32/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_fall_limit(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003886u, call, "sor1_fall_limit", 0u)
