/*
 * $009128 sor1_scores_open: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF4A 80 --set8 FFFF4B 01 --set8 FFFC06 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF4A 80 --set8 FFFF4B 01 --set8 FFFC06 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF4A 80 --set8 FFFF4B 01 --set8 FFFC06 01 --set8 FFFC05 80 --set8 FFFC09 80 --set8 FFFF00 00 --set8 FFFF01 14
 * @dead $FFF600 $FFF7FF
 * @mutant s/48u), 2u);/48u), 3u);/
 * @mutant s/46u), 2u);/46u), 3u);/
 * @mutant s/ + 2u));/ + 3u));/
 * @mutant s/0u) + 2u)/0u) - 2u)/
 * @mutant s/^    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);$//
 * @mutant s/^    sor1_vdp_clear();$//
 * @mutant s/^    sor1_scores_screen();$//
 * @mutant s/^    sor1_pads_ignore();$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);$//
 * @mutant s/^    sor1_w16(0xFFFF00u, (uint16_t)(sor1_r16(0xFFFF00u) + 2u));$//
 * @mutant s/16(0xFFFF48u), /16(0xFFFF4Au), /
 * @mutant s/16(0xFFFF46u), /16(0xFFFF48u), /
 * @mutant s/16(0xFFFF00u, (/16(0xFFFF02u, (/
 * @mutant s/16(0xFFFF00u) +/16(0xFFFF02u) +/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_scores_open();
    return true;
}

SOR1_PARITY_ENTRY(0x009128u, call, "sor1_scores_open", 0u)
