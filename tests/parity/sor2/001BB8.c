/*
 * $001BB8 sor2_add_score: the player in A2, the end of the points in A1.
 * It restores D1-D4, A6 and SR; its callers read none of A0, A1 or D0.
 * Work RAM and the port writes (from $001CC4 and the sound request) are
 * compared.
 *
 * @every 2
 * @sweep 97 0 65535 --step 5 --max 2
 * @sweep 96 -4 4 --set8 96 99 --set8 97 99 --set8 98 99 --max 16
 * @sweep B2 0 65535 --step 7 --set8 B0 00 --set8 B1 00 --max 2
 * @sweep B2 0 65535 --step 97 --set8 B0 00 --set8 B1 00 --or8 FFFCFE 01 --max 2
 * @mutant s/if (lo > 9u) res += 6u;/if (lo > 10u) res += 6u;/
 * @mutant s/res > 0x99u ? 1u/res > 0x98u ? 1u/
 * @mutant s/sor2_w8(self + OBJ_SCORE + i, 0x99u)/sor2_w8(self + OBJ_SCORE + i, 0x98u)/
 * @mutant s/\& 0xFCu)/\& 0xF8u)/
 * @mutant s/(sor2_r16(self + OBJ_LIVES) + 1u)/(sor2_r16(self + OBJ_LIVES) + 2u)/
 * @mutant s/sor2_w8(self + OBJ_SCORE_DIRTY, 0xFFu);//
 * @mutant s/while (sor2_r8(NO_EXTRA_LIVES) == 0u)/while (1)/
 * @mutant s/sor2_sound_request(SOUND_EXTRA_LIFE)/sor2_sound_request(0x0429u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_add_score(in->a[2], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x001BB8u, call, "sor2_add_score", 2u)
