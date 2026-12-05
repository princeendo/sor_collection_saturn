/*
 * $008ED6 sor2_tally_step: one past the count's three BCD bytes in A0.
 * Its callers read C alone, compared here; work RAM and the sound
 * request are compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFC09 80
 * @sweep FFFC22 0 0 --set8 FFFC0B 10
 * @sweep FFFC22 0 0 --set8 FFFC11 00
 * @sweep FFFC22 0 0 --or8 FFFC11 01
 * @sweep FFFC88 0 0 --set8 FFFC88 00 --set8 FFFC89 00 --set8 FFFC8A 00 --set8 FFFC8B 00 --set8 FFFC8C 00 --set8 FFFC8D 00 --set8 FFFC8E 00 --set8 FFFC8F 00 --set8 FFFC90 00 --set8 FFFC91 00 --set8 FFFC92 00 --set8 FFFC93 00
 * @sweep FFFC8A 0 65535 --step 61 --max 1
 * @sweep FFFC8E 0 65535 --step 61 --max 1
 * @sweep FFFC92 0 65535 --step 61 --max 1
 * @mutant s/\& 0xF0u) != 0u/\& 0x70u) != 0u/
 * @mutant s/sor2_w32(end - 3u, 0u);/sor2_w32(end - 3u, 1u);/
 * @mutant s/== 0u) return false;/== 0u) return true;/
 * @mutant s/STEP_BCD + 2u - i/STEP_BCD + 1u - i/
 * @mutant s/if (lo < 0) res -= 6;/if (lo < 0) res -= 5;/
 * @mutant s/if (\*x != 0u) res -= 0x60;/if (*x != 0u) res -= 0x66;/
 * @mutant s/0x01u) != 0u) sor2_sound_request/0x01u) == 0u) sor2_sound_request/
 * @mutant s/sor2_sound_request(SOUND_TICK)/sor2_sound_request(0x0444u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_tally_step(in->a[0]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x008ED6u, call, "sor2_tally_step", 0u)
