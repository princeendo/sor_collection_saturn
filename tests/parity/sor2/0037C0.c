/*
 * $0037C0 sor2_bg_scroll_step_to_mark: Stage 8, sections 2-8, through
 * $003162's jump. D3.B, D6.W, D7.W and A6 (`in`, or what the tail's
 * drawing leaves) are compared, and work RAM and the port writes (the
 * sound request runs the cartridge's driver). The sweeps, in section 2
 * (mark $03E0), put the background Y at the mark and one below it (the
 * sound).
 *
 * @from 116070
 * @every 15
 * @sweep FFFC22 0 0 --set8 FFFC45 02 --set8 FFFC1E 03 --set8 FFFC1F E0 --max 32
 * @sweep FFFC22 0 0 --set8 FFFC45 02 --set8 FFFC1E 03 --set8 FFFC1F E1 --max 32
 * @sweep FFFC80 -1 -1 --set8 FFFC45 02 --set8 FFFC1E 04 --set8 FFFC1F 00 --max 32
 * @mutant s/if (mark == sor2_r16(BACK_Y)) return in;/if (0) return in;/
 * @mutant s/STEP_MARKS = 0x0037B6u/STEP_MARKS = 0x0037B8u/
 * @mutant s/(uint16_t)(sor2_r16(BACK_Y) - 1u)/(uint16_t)(sor2_r16(BACK_Y) - 2u)/
 * @mutant s/sor2_sound_request(SOUND_STEPPED)/sor2_sound_request(0x044Au)/
 * @mutant s/return sor2_scroll_draw_tail(in);/return in;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_step_to_mark(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x0037C0u, call, "sor2_bg_scroll_step_to_mark", 0u)
