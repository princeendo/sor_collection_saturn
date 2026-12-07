/*
 * $01F544 sor2_kind30_spark: the enemy in A2, from $01F3FC, which reads
 * no register it leaves.
 *
 * @from 128400
 * @every 1
 * @sweep FFFC10 0 3 --step 1
 * @sweep FFFC22 0 0 --or8 0F 01
 * @mutant s/FRAME_COUNT) \& 0x03u/FRAME_COUNT) \& 0x01u/
 * @mutant s/SPARK_COUNT = 13u/SPARK_COUNT = 1u/
 * @mutant s/\& 7u) + 0x4Au/\& 3u) + 0x4Au/
 * @mutant s/sor2_random() << 2)/sor2_random() << 1)/
 * @mutant s/0xFFFEC000u/0xFFFE8000u/
 * @mutant s/0xFFBA0000u/0xFFBC0000u/
 * @mutant s/0u - sor2_r32(move + 0x08u)/sor2_r32(move + 0x08u)/
 * @mutant s/(uint16_t)(sor2_r16(linked + OBJ_Y) + 1u)/sor2_r16(linked + OBJ_Y)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_spark(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F544u, call, "sor2_kind30_spark", 2u)
