/*
 * $0058E0 sor1_panel_letter: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB860 00 --set8 FFB861 00 --set8 FFB862 00 --set8 FFB863 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB860 00 --set8 FFB861 04 --set8 FFB862 00 --set8 FFB863 05 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB860 00 --set8 FFB861 02 --set8 FFB862 00 --set8 FFB863 1A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8E0 00 --set8 FFB8E1 04 --set8 FFB8E2 00 --set8 FFB8E3 03 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB860 FF --set8 FFB861 FE --set8 FFB862 00 --set8 FFB863 04 --setreg A0 FFFFB800
 * @mutant s/0xFF6064u/0xFF6066u/
 * @mutant s/0xFF6098u/0xFF6096u/
 * @mutant s/0x005904u/0x005905u/
 * @mutant s/letter + 0x07C0u/letter + 0x07C1u/
 * @mutant s/player + 0x60u)/player + 0x62u)/
 * @mutant s/(uint32_t)(int32_t)(int16_t)sor1_r16(player + 0x60u)/0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_panel_letter(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0058E0u, call, "sor1_panel_letter", 0u)
