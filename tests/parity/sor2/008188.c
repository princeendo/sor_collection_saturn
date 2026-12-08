/*
 * $008188 sor2_area_flow: the caller's D3.B, D6.W, D7.W and A6 (for the
 * area end handlers). Its callers read no register it leaves; work RAM,
 * the port writes and the sound driver's work are compared. The route
 * calls it once a frame; @every 24 keeps the captures in Stage 1. An
 * area's end stops at its handler's or $00910C's first frame wait.
 * Sweeps: the script timer running (with and without its warning bit),
 * and the area's end ($FFFC4A set) in each kind of area: $00839C (area
 * 0), $008506 (area 3), $008452 (area 5); area 7 runs
 * $00839C and goes on to area 8, outside the stage's seven.
 *
 * Two more sweeps force later stages' ends: stage word $06 area $02
 * ($00845C) and stage $08 area $02 ($008510).
 *
 * Area 6 ($00897E, the stage clear) has a sweep too: its replays run
 * through its sound $010B (device reads answered, D-118) to its first
 * frame wait, in the title letters. Not checked: the next stage
 * ($FFFC44 back to 0), which only follows $00897E's waits (these
 * replays stop at the first wait); $00897E's own spec checks the rest.
 *
 * @every 24
 * @sweep FFFA40 1 40 --step 3
 * @sweep FFFA40 1 40 --step 3 --or8 FFFA5E 10
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC45 00
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC45 06
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC45 0A
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC45 0E
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC45 0C
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC43 06 --set8 FFFC45 02
 * @sweep FFFC22 0 0 --set8 FFFC4A 01 --set8 FFFC43 08 --set8 FFFC45 02
 * @mutant s/case 0x00845Cu: d2 = sor2_area_walk_off(d3, d2); break;//
 * @mutant s/case 0x008510u: d2 = sor2_end_fade(d6, d7, a6, d2); break;//
 * @mutant s/case 0x00897Eu: d2 = sor2_stage_clear(); break;/case 0x00897Eu: d2 = sor2_stage_clear_last(); break;/
 * @mutant s/if ((t \& 0x18u) != 0u) {/if ((t \& 0x08u) != 0u) {/
 * @mutant s/if ((f \& 0x10u) == 0u) sor2_sound_request(0x0439u);/sor2_sound_request(0x0439u);/
 * @mutant s/sor2_w8(SCRIPT_FLAGS, (uint8_t)(f | 0x10u));//
 * @mutant s/sor2_w8(SCRIPT_FLAGS, (uint8_t)(sor2_r8(SCRIPT_FLAGS) \& ~0x10u));//
 * @mutant s/if (sor2_r8(AREA_DONE) == 0u) return;/if (sor2_r8(AREA_DONE) != 0u) return;/
 * @mutant s/case 0x008506u: d2 = sor2_end_fade_sound(d6, d7, a6, d2); break;/case 0x008506u: d2 = sor2_end_fade(d6, d7, a6, d2); break;/
 * @mutant s/case 0x008452u: d2 = sor2_area_walk_off_sound(d3, d2); break;/case 0x008452u: d2 = sor2_area_walk_off(d3, d2); break;/
 * @mutant s/sor2_w16(TIMER, 0x9900u);/sor2_w16(TIMER, 0x9800u);/
 * @mutant s/sor2_w8(AREA_DONE, 0u);/sor2_w8(AREA_DONE, 1u);/
 * @mutant s/sor2_w16(AREA, (uint16_t)(sor2_r16(AREA) + 2u));/sor2_w16(AREA, (uint16_t)(sor2_r16(AREA) + 4u));/
 * @mutant s/if (sor2_r16(AREA) != areas) {/if (sor2_r16(AREA) == areas) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_flow((uint8_t)in->d[3], (uint16_t)in->d[6], (uint16_t)in->d[7], in->a[6], in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x008188u, call, "sor2_area_flow", 6u)
