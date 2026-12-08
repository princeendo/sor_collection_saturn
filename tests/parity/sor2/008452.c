/*
 * $008452 sor2_area_walk_off_sound: the caller's D3.B. Its caller reads
 * no register it leaves. Every call is captured (7; Stage 1's at frame
 * 13187). Replays stop at the first frame wait, after the sound request
 * 1 (the cartridge's driver) and the health top-up; $00845C's spec says
 * what is not checked past it.
 *
 * @every 1
 * @mutant s/    sor2_sound_request(1u);/    sor2_sound_request(2u);/
 * @mutant s/    sor2_sound_request(1u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor2_area_walk_off_sound((uint8_t)in->d[3], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x008452u, call, "sor2_area_walk_off_sound", 2u)
