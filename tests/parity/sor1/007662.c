/*
 * $007662 sor1_window: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFC900 00 --set8 FFC980 00 --set8 FFCA00 00 --set8 FFCA80 00 --set8 FFCB00 00 --set8 FFCB80 00 --set8 FFCC00 00 --set8 FFCC80 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 00 --set8 FFCB00 00 --set8 FFCB80 00 --set8 FFCC00 00 --set8 FFCC80 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --setreg A0 FFFFD900
 * @mutant / sor1_window(/,/^}/s/case 0u: window_start(object); break;/case 0u: window_break(object); break;/
 * @mutant / sor1_window(/,/^}/s/case 1u: window_break(object); break;/case 1u: window_start(object); break;/
 * @mutant s/0x44u);/0x45u);/
 * @mutant s/0x06EDBCu/0x06ED4Au/
 * @mutant s/0xC2u/0xC3u/
 * @mutant s/0xFFFA0Du, 1u/0xFFFA0Du, 2u/
 * @mutant s/- 0x10u), z/- 0x11u), z/
 * @mutant s/+ 0x14u) - 4u/+ 0x14u) - 5u/
 * @mutant s/y - 4u/y - 5u/
 * @mutant s/0x00773Au + from\[5\]/0x00773Au + from[4]/
 * @mutant s/0x1Cu, (uint32_t)(int32_t)(int16_t)/0x1Cu, (uint32_t)/
 * @mutant s/sor1_be16(from + 2) << 8/sor1_be16(from) << 8/
 * @mutant s/0x0Bu, from\[4\]/0x0Bu, from[5]/
 * @mutant s/0x45000003u/0x45000002u/
 * @mutant s/to + 4u, 5u/to + 4u, 6u/
 * @mutant s/to + 6u, 0x0Du/to + 6u, 0x0Eu/
 * @mutant s/i < 21u/i < 20u/
 * @mutant s/i % 3u == 2u/i % 3u == 1u/
 * @mutant s/\[0\], 8u);/[0], 4u);/
 * @mutant s/0xFFFA18u, 1u/0xFFFA18u, 2u/
 * @mutant s/^    sor1_container_end(object);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_window(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007662u, call, "sor1_window", 0u)
