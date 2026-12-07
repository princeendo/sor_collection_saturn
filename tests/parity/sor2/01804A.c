/*
 * $01804A sor2_kind34_leap_attack: the object in A2 and the dispatcher's D3.B
 * (for $004FB2). Its dispatcher reads no register it leaves; work RAM is
 * compared.
 *
 * @from 120000
 * @every 1
 * @mutant s/+ 0x00002000u;/+ 0x00003000u;/
 * @mutant s/\* 3u);/\* 2u);/
 * @mutant s/speed + 0x00012000u/speed + 0x00011000u/
 * @mutant s/0xFFFB8000u);/0xFFFC8000u);/
 * @mutant s/frame == 5u) {/frame == 6u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_leap_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01804Au, call, "sor2_kind34_leap_attack", 2u)
