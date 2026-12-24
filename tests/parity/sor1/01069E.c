/*
 * $01069E sor1_sound_queue: D7.B is the request. The callers of $0014F2 read Z after it:
 * sor1_options_move() works that out itself.
 *
 * @sweep FFF00A 0 256 --step 256
 * @sweep FFF00B 0 255
 * @sweep FFF00A 0 0 --set8 FFF00A 91 --set8 FFF00B 92 --set8 FFF00C 93 --setreg D7 94
 * @mutant s/== request) return/== request) break/
 * @mutant s/SLOTS = 3/SLOTS = 2/
 * @mutant s/SLOTS = 3/SLOTS = 4/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_sound_queue((uint8_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x01069Eu, call, "sor1_sound_queue", 0u)
