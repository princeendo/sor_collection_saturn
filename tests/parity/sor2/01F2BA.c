/*
 * $01F2BA sor2_debris_step_light: the record in A2, the slot in A1. Its caller reads no
 * register it leaves; work RAM is compared. The route's pieces are new
 * (life about $70, high up), so the sweeps set the life to $15 and $16
 * (the blink from $14) and the height to $10 (a landing).
 *
 * @every 1
 * @from 128400
 * @sweep 18 0 1 --set8 18 00 --set8 19 15
 * @sweep FFFC22 0 0 --set8 14 00 --set8 15 10
 * @mutant s/0x00002000u); }/0x00003000u); }/
 * @mutant s/life <= 0x14u/life <= 0x13u/
 * @mutant s/vz >> 2)/vz >> 1)/
 * @mutant s/VISIBLE) ^ 0x10u/VISIBLE) ^ 0x20u/
 * @mutant s/sor2_w32(slot + SLOT_Y, sor2_r32(slot + SLOT_Y) + sor2_r32(rec + REC_Z));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_debris_step_light(in->a[2], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F2BAu, call, "sor2_debris_step_light", 2u)
