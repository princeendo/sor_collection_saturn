/*
 * $01F1D4 sor2_kind30_spark_from: the enemy in A2, the X speed in D4 and the
 * partner's Y step in D5.W. Its callers ($01EF9C, $01EFF2, $01F064) read
 * no register it leaves; work RAM is compared.
 *
 * @from 126590
 * @every 2
 * @sweep D0 0 0 --set8 D1 00
 * @sweep D0 0 0 --set8 D1 00 --or8 0F 01
 * @sweep D0 0 0 --set8 D1 00 --or8 FFFA60 80 --or8 FFFA80 80
 * @sweep D0 0 0 --set8 D1 00 --set8 FFFA60 00 --set8 FFFA80 00 --set8 FFFAA0 00 --set8 FFFAC0 00 --set8 FFFAE0 00 --set8 FFFB00 00 --set8 FFFB20 00 --set8 FFFB40 00 --set8 FFFB60 00 --set8 FFFB80 00 --set8 FFFBA0 00 --set8 FFFBC0 00 --set8 FFFBE0 80
 * @mutant s/\& 7u) != 0u) return;/\& 3u) != 0u) return;/
 * @mutant s/SPARK_COUNT = 13u/SPARK_COUNT = 12u/
 * @mutant s/(sor2_r16(partner + OBJ_Y) + dy)/(sor2_r16(partner + OBJ_Y) - dy)/
 * @mutant s/\& 7u) + 0x4Au)/\& 7u) + 0x4Cu)/
 * @mutant s/\& 0x3FFFu) + speed_x/\& 0x1FFFu) + speed_x/
 * @mutant s/0xFFFEC000u/0xFFFED000u/
 * @mutant s/0xFFC00000u/0xFFD00000u/
 * @mutant s/shift = 0x00100000u/shift = 0x00200000u/
 * @mutant s/uint32_t shift = 0xFFF00000u/uint32_t shift = 0xFFE00000u/
 * @mutant s/MOT_18, 0x36u)/MOT_18, 0x37u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_spark_from(in->a[2], in->d[4], (uint16_t)in->d[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F1D4u, call, "sor2_kind30_spark_from", 2u)
