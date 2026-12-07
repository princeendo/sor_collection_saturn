/*
 * $01DC8C sor2_kind44_bounce: the enemy in A2. Its caller reads no register it leaves;
 * work RAM and the sound requests are compared.
 *
 * @every 1
 * @from 110200
 * @sweep D2 0 7
 * @mutant s/>= 0x3000u/>= 0x2000u/
 * @mutant s/0xFFFB0000u/0xFFFC0000u/
 * @mutant s/signs\[0\], speed/signs[1], speed/
 * @mutant s/sor2_sound_request(0x043Bu)/sor2_sound_request(0x043Au)/
 * @mutant s/<< 16) >> 4)/<< 16) >> 3)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind44_bounce(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01DC8Cu, call, "sor2_kind44_bounce", 2u)
