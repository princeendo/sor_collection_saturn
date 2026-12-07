/*
 * $003776 sor2_bg_scroll_lower_to_mark: Stage 7, sections 6-$10, through
 * $003162's jump. D3.B, D6.W, D7.W and A6 (`in`, or what the tail's
 * drawing leaves) are compared, and work RAM and the port writes (the
 * sound request runs the cartridge's driver). The sweeps, in section 6
 * (mark $0600), put the background Y at the mark, half a pixel above it
 * (the sound) and the X at $FE40.
 *
 * @from 99900
 * @every 19
 * @sweep FFFC22 0 0 --set8 FFFC45 06 --set8 FFFC1E 06 --set8 FFFC1F 00 --max 32
 * @sweep FFFC22 0 0 --set8 FFFC45 06 --set8 FFFC1E 06 --set8 FFFC1F 01 --set8 FFFC20 00 --max 32
 * @sweep FFFC22 0 0 --set8 FFFC45 06 --set8 FFFC1E 06 --set8 FFFC1F 01 --set8 FFFC20 80 --max 32
 * @sweep FFFC22 0 0 --set8 FFFC45 06 --set8 FFFC1E 07 --set8 FFFC1A FE --set8 FFFC1B 40 --max 32
 * @mutant s/if (mark == sor2_r16(BACK_Y)) return in;/if (0) return in;/
 * @mutant s/LOWER_MARKS = 0x003764u/LOWER_MARKS = 0x003766u/
 * @mutant s/if (sor2_r16(BACK_X) != WAVE_COLUMNS_X) //
 * @mutant s/sor2_w32(BACK_Y, sor2_r32(BACK_Y) - 0x8000u)/sor2_w32(BACK_Y, sor2_r32(BACK_Y) - 0x4000u)/
 * @mutant s/sor2_w32(BACK_X, sor2_r32(BACK_X) - 0x8000u)/sor2_w32(BACK_X, sor2_r32(BACK_X) - 0x4000u)/
 * @mutant s/sor2_sound_request(SOUND_LOWERED)/sor2_sound_request(0x044Cu)/
 * @mutant s/return sor2_scroll_draw_tail(in);/return in;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_lower_to_mark(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003776u, call, "sor2_bg_scroll_lower_to_mark", 0u)
