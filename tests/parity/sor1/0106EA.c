/*
 * $0106EA sor1_play_open: no argument, no result.
 *
 * @sweep FFFF02 0 7 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 03 --set8 FFFF06 11 --set8 FFFF07 11 --set8 FFFF18 01 --set8 FF0000 11 --set8 FFFCFF 22 --set8 FFFD00 33 --set8 FFFF46 81 --set8 FFFF48 81 --set8 FFFF49 34
 * @sweep FFFF02 0 7 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF04 00 --set8 FFFF05 03 --set8 FFFF06 11 --set8 FFFF07 11 --set8 FFFF18 03 --set8 FF0000 11 --set8 FFFCFF 22 --set8 FFFD00 33 --set8 FFFF46 81 --set8 FFFF48 81 --set8 FFFF49 34
 * @through-waits
 * @unreplayable
 * @dead $FFF600 $FFF7FF
 * @mutant s/to < 0x/to <= 0x/
 * @mutant s/48u), 2u);/48u), 3u);/
 * @mutant s/+= 128u) (/+= 129u) (/
 * @mutant s/o, 0u);/o, 1u);/
 * @mutant s/F06u, 0u);/F06u, 1u);/
 * @mutant s/T, 0u);/T, 1u);/
 * @mutant s/A1Fu, 1u);/A1Fu, 2u);/
 * @mutant s/    sor1_w16(FADE, 0x40u);/    sor1_w16(FADE, 0x41u);/
 * @mutant s/A04u, 1u);/A04u, 2u);/
 * @mutant s/46u), 2u);/46u), 3u);/
 * @mutant s/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 3u));/
 * @mutant s/re(0x01079Au, 1/re(0x1079Bu, 1/
 * @mutant s/u, 11u, 1/u, 12u, 1/
 * @mutant s/u, 11u);/u, 12u);/
 * @mutant s/u, 0xF5u);/u, 0xF6u);/
 * @mutant s/u, 0x0Bu);/u, 0xCu);/
 * @mutant s/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) - 2u));/
 * @mutant s/^    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);$//
 * @mutant s/^    sor1_vdp_clear();$//
 * @mutant s/^    sor1_w16(0xFFFF06u, 0u);$//
 * @mutant s/^    sor1_w16(PART, 0u);$//
 * @mutant s/^    sor1_w8(0xFFFA1Fu, 1u);$//
 * @mutant s/^    sor1_w8(0xFFFA04u, 1u);$//
 * @mutant s/^    sor1_time_start();$//
 * @mutant s/^    sor1_z80_load();$//
 * @mutant s/^    sor1_demo_start();$//
 * @mutant s/^    sor1_planes_load();$//
 * @mutant s/^    sor1_stage_tiles();$//
 * @mutant s/^    sor1_cycles_start();$//
 * @mutant s/^    sor1_panel_tiles();$//
 * @mutant s/^    sor1_panel_palette();$//
 * @mutant s/^    sor1_stage_script_start();$//
 * @mutant s/^    sor1_picture_start();$//
 * @mutant s/^    sor1_pads_ignore();$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);$//
 * @mutant s/^    sor1_objects_frame();$//
 * @mutant s/^    sor1_sprites_before(0x01079Au, 11u, 11u);$//
 * @mutant s/16(0xFFFF48u), /16(0xFFFF4Au), /
 * @mutant s/ < 0xFFFD00u; t/ < 0xFFFD02u; t/
 * @mutant s/16(0xFFFF06u, 0/16(0xFFFF08u, 0/
 * @mutant s/w8(0xFFFA1Fu, 1/w8(0xFFFA21u, 1/
 * @mutant s/w8(0xFFFA04u, 1/w8(0xFFFA06u, 1/
 * @mutant s/16(0xFFFF46u), /16(0xFFFF48u), /
 * @mutant s/d8(0xFFFA03u, 0/d8(0xFFFA05u, 0/
 * @mutant s/d8(0xFFFA02u, 0/d8(0xFFFA04u, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_play_open();
    return true;
}

SOR1_PARITY_ENTRY(0x0106EAu, call, "sor1_play_open", 0u)
