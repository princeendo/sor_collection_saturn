/*
 * $0091A0 sor1_bonus_mode_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFF18 03
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFF18 03
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFF18 03
 * @through-waits
 * @dead $FFF600 $FFF7FF
 * @mutant s/48u), 2u);/48u), 3u);/
 * @mutant s/46u), 2u);/46u), 3u);/
 * @mutant s/DE) + 2u));/DE) + 3u));/
 * @mutant s/DE) + 2u)/DE) - 2u)/
 * @mutant s/^    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);$//
 * @mutant s/^    sor1_vram_c000_clear();$//
 * @mutant s/^    sor1_vram_e000_clear();$//
 * @mutant s/^    sor1_planes_data_clear();$//
 * @mutant s/^    sor1_bonus_start();$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);$//
 * @mutant s/^    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));$//
 * @mutant s/^    sor1_bonus_mode();$//
 * @mutant s/16(0xFFFF48u), /16(0xFFFF4Au), /
 * @mutant s/16(0xFFFF46u), /16(0xFFFF48u), /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_mode_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0091A0u, call, "sor1_bonus_mode_start", 0u)
