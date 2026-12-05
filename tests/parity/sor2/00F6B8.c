/*
 * $00F6B8 sor2_random: no register inputs. Its callers read D0.W (two
 * read D0 as a long, whose upper word it keeps); D0.W is compared.
 *
 * @every 35
 * @sweep FFFCDA -32768 32767 --step 4099 --max 16
 * @mutant s/(uint16_t)(s << 2) | (uint16_t)(s >> 14)/(uint16_t)(s << 3) | (uint16_t)(s >> 13)/
 * @mutant s/(rol2 ^ s) \& 1u/rol2 \& 1u/
 * @mutant s/(uint16_t)(s << 1) |/(uint16_t)(s << 2) |/
 * @mutant s/    sor2_w16(RANDOM_STATE, next);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_random() == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00F6B8u, call, "sor2_random", 2u)
