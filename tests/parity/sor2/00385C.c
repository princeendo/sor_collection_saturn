/*
 * $00385C sor2_scroll_camera: D3.B, D6.W, D7.W and A6 pass through, or
 * hold what the draws ($003BE0, $003CCA) leave; the stage frame $00762C
 * passes them on to $008188. They are compared with work RAM and the
 * port writes. The test of +2
 * against 0 is not checked: no section of any stage scrolls up with +2
 * zero ($003996's lists), and other sections' maps are not in Stage 1's
 * packs.
 *
 * @every 234
 * @sweep FFFC84 -2 0 --max 640
 * @sweep FFFC86 0 2 --max 640
 * @mutant s/(uint8_t)rom16(limits + 6u) == 1u/(uint8_t)rom16(limits + 6u) == 0u/
 * @mutant s/< 0x80;/< 0x7F;/
 * @mutant s/(uint16_t)(y + 1u)/(uint16_t)(y + 2u)/
 * @mutant s/(uint16_t)(x - 1u)/(uint16_t)(x - 2u)/
 * @mutant s/(uint16_t)(y \* 2u)/(uint16_t)(y * 3u)/
 * @mutant s/(int16_t)x <= (int16_t)rom16(limits)/(int16_t)x < (int16_t)rom16(limits)/
 * @mutant s/stage_list(DRAW_LISTS), 0xF0u/stage_list(DRAW_LISTS), 0xE0u/
 * @mutant s/< 0 \&\& (int16_t)sor2_r16(PLAYER2/< 0 || (int16_t)sor2_r16(PLAYER2/
 * @mutant s/!holds_camera(PLAYER2, OBJ_SHADOW_Y, y)/true/
 * @mutant s/holds_camera(PLAYER2, OBJ_SHADOW_X, edge)) return in;/false) return in;/
 * @mutant s/rom16(limits + 4u) != y/rom16(limits + 2u) != y/
 * @mutant s/if (new_x == sor2_r16(LAST_COLUMN)) return in;//
 * @mutant s/if (new_y != sor2_r16(LAST_ROW))/if (1)/
 * @mutant s/sor2_w16(DRAW_Y, sor2_r16(CAMERA_Y));/sor2_w16(DRAW_Y, sor2_r16(CAMERA_X));/
 * @mutant s/    in.d2 = (in.d2 \& 0xFFFF0000u) | (uint16_t)(sor2_r16(SECTION) << 2);/    in.d2 = (in.d2 \& 0xFFFF0000u) | sor2_r16(SECTION);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_scroll_camera(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x00385Cu, call, "sor2_scroll_camera", 1u)
