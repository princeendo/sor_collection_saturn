/*
 * $00385C sor2_scroll_camera: no register input. Its callers ($005E1A,
 * $0076A0 and others) read none of the registers it leaves; work RAM and
 * the port writes (from $003BE0, $003CCA) are compared. The test of +2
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
 * @mutant s/holds_camera(PLAYER2, OBJ_SHADOW_X, edge)) return;/false) return;/
 * @mutant s/rom16(limits + 4u) != y/rom16(limits + 2u) != y/
 * @mutant s/if (new_x == sor2_r16(LAST_COLUMN)) return;//
 * @mutant s/if (new_y != sor2_r16(LAST_ROW))/if (1)/
 * @mutant s/sor2_w16(DRAW_Y, sor2_r16(CAMERA_Y));/sor2_w16(DRAW_Y, sor2_r16(CAMERA_X));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_scroll_camera();
    return true;
}

SOR2_PARITY_ENTRY(0x00385Cu, call, "sor2_scroll_camera", 1u)
