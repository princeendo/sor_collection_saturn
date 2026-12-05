/*
 * $00E45E sor2_object_from_record: the object in A2. Its callers read no register it leaves; work RAM is compared.
 *
 * @every 1
 * @join-every 1
 * The route's records (0-10) have a zero rotated word and no bits 13-14
 * in the last word; the sweep reads records 11-20 and 50-54 for those paths.
 * @sweep 32 0 9 --set8 33 0B
 * @sweep 32 0 4 --set8 33 32
 * @mutant s/(w >> 3) | (w << 13)/(w >> 2) | (w << 14)/
 * @mutant s/\& 0x9FFFu/\& 0xFFFFu/
 * @mutant s/sor2_w8(self + 0x1Eu, 0x1Cu);/sor2_w8(self + 0x1Eu, 0x1Du);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_object_from_record(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E45Eu, call, "sor2_object_from_record", 2u)
