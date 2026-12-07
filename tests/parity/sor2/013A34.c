/*
 * $013A34 sor2_kind26_stage6_sounds: no arguments; its callers read no
 * register it leaves. Work RAM (the sound driver's queue) is compared.
 *
 * @from 61500
 * @every 1
 * @sweep FFFC42 -6 6 --max 32
 * @mutant s/!= 6u/!= 5u/
 * @mutant s/SOUND_B = 0x074Fu/SOUND_B = 0x0750u/
 * @mutant s/SOUND_A = 0x0450u/SOUND_A = 0x0451u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_kind26_stage6_sounds();
    return true;
}

SOR2_PARITY_ENTRY(0x013A34u, call, "sor2_kind26_stage6_sounds", 2u)
