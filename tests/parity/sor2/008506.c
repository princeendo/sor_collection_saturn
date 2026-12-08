/*
 * $008506 sor2_end_fade_sound: as $008510, after the sound request 1.
 * A replay ends at $008812's first frame wait; work RAM (the sound
 * driver's too) and the port writes up to it are compared.
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00 --set8 FFEF82 00 --set8 FFEF83 01
 * @mutant s/sor2_sound_request(SOUND_END);//
 * @mutant s/sor2_sound_request(SOUND_END);/sor2_sound_request(0x0002u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_end_fade_sound((uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x008506u, call, "sor2_end_fade_sound", 0u)
