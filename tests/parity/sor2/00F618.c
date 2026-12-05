/*
 * $00F618 sor2_aim_at: the enemy in A2, its target in A0 and the ways in
 * D1, from $00F234. Its callers ($0125D2, $014216, $017002) read D0 and
 * D1, which are compared.
 *
 * @every 1
 * @sweep 20 -300 300 --step 7 --max 64
 * @sweep 24 -100 100 --step 3 --or8 0F 01 --max 32
 * @sweep 24 -100 100 --step 3 --set8 0F 00 --setreg D1 1 --max 32
 * @sweep 24 -150 150 --set8 0F 00 --max 16
 * @mutant s/x -= 0x00180000u/x -= 0x00100000u/
 * @mutant s/+ 0x000C0000u/+ 0x000D0000u/
 * @mutant s/d0 = 0x00010000;/d0 = 0x00020000;/
 * @mutant s/(dirs \& 1u)/(dirs \& 0u)/
 * @mutant s/>> 8;/>> 7;/g
 * @mutant s/((ax | ay) \& 0x00010000u)/((ax | ay) \& 0x00020000u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_pos_t r = sor2_aim_at(in->a[2], in->a[0], (uint16_t)in->d[1]);
    return r.x == ref->end.d[0] && r.y == ref->end.d[1];
}

SOR2_PARITY_ENTRY(0x00F618u, call, "sor2_aim_at", 2u)
