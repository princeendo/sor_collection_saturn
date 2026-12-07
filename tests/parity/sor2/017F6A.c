/*
 * $017F6A sor2_kind34_leap_aim: enemy kind $22 in A2. Its caller
 * ($0179A4) reads no register it leaves; work RAM (the speeds and the
 * random state) is compared. A sweep moves the object far from the
 * camera so that a DIVS overflows (the dividend's low word is kept).
 *
 * @every 1
 * @from 42800
 * @sweep 20 -32768 32767 --step 4099 --max 32
 * @sweep 24 -32768 32767 --step 4099 --max 32
 * @mutant s/divs_ext(x, 0x500)/divs_ext(x, 0x400)/
 * @mutant s/(x, 0x500) << 5/(x, 0x500) << 4/
 * @mutant s/(y, 0x500) << 5/(y, 0x500) << 4/
 * @mutant s/0xFFFB0000u/0xFFFC0000u/
 * @mutant s/0x00A00000u/0x00B00000u/
 * @mutant s/sor2_random_below(0x40u)/sor2_random_below(0x41u)/
 * @mutant s/if (q < -32768 || q > 32767) return (int16_t)(uint16_t)n;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_leap_aim(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x017F6Au, call, "sor2_kind34_leap_aim", 2u)
