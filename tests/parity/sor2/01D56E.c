/*
 * $01D56E sor2_twin_hit_test: the object in A2, the caller's D3.B. Its
 * callers read no register it leaves; work RAM and the sound requests are
 * compared.
 *
 * @every 4
 * @unreplayable
 * @from 16000
 * @sweep FFFC6A 0 0 --set8 FFFC6A 00 --set8 FFFC6B 00
 * @sweep FFFC6A 0 0 --set8 FFFC6A 00 --set8 FFFC6B 02
 * @mutant s/sor2_r16(LEVEL) != 0u) sor2_enemy/sor2_r16(LEVEL) > 2u) sor2_enemy/
 * @mutant s/sor2_r16(LEVEL) != 0u) sor2_enemy/sor2_r16(LEVEL) == 0u) sor2_enemy/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_twin_hit_test(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D56Eu, call, "sor2_twin_hit_test", 2u)
