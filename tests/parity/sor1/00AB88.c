/*
 * $00AB88 sor1_span_meets: the end of the span A2, the bytes A3, the place D1; D7 is the answer.
 *
 * @sweep FFFF00 0 0 --set8 FFB870 01 --set8 FFB871 00 --set8 FFB872 01 --set8 FFB873 20 --setreg A2 FFB872 --setreg A3 1AB8E --setreg D1 128
 * @sweep FFFF00 0 0 --set8 FFB870 01 --set8 FFB871 00 --set8 FFB872 01 --set8 FFB873 20 --setreg A2 FFB872 --setreg A3 1AB8E --setreg D1 129
 * @sweep FFFF00 0 0 --set8 FFB870 01 --set8 FFB871 00 --set8 FFB872 01 --set8 FFB873 20 --setreg A2 FFB872 --setreg A3 1AB8E --setreg D1 F8
 * @sweep FFFF00 0 0 --set8 FFB870 01 --set8 FFB871 00 --set8 FFB872 01 --set8 FFB873 20 --setreg A2 FFB872 --setreg A3 1AB8E --setreg D1 F7
 * @mutant s/from <= (/from < (/
 * @mutant s/to >= (/to > (/
 * @mutant s/int32_t)(int8_t)bytes\[0\]/int32_t)bytes[0]/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_span_meets(in->a[2], in->a[3], (uint16_t)in->d[1]) == (ref->end.d[7] != 0u);
}

SOR1_PARITY_ENTRY(0x00AB88u, call, "sor1_span_meets", 0u)
