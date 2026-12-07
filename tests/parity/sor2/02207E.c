/*
 * $02207E sor2_ending_picture3: no inputs; its caller reads no register
 * it leaves. Work RAM is compared.
 *
 * @from 134590
 * @every 1
 * @mutant s/0x02BB5Au, 0x02F3B2u/0x02BB5Bu, 0x02F3B2u/
 * @mutant s/0x02F3B2u, 0x02F8EAu/0x02F3B3u, 0x02F8EAu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_picture3();
    return true;
}

SOR2_PARITY_ENTRY(0x02207Eu, call, "sor2_ending_picture3", 0u)
