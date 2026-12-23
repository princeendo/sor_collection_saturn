/*
 * $00C924 sor1_title_78: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD901 0A --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD901 0B --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD901 0A --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD901 0B --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 01 --set8 FFD955 01 --set8 FFD901 0A --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 01 --set8 FFD955 01 --set8 FFD901 0B --setreg A0 FFFFD900
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) != 0u) {/
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) == 1u) {/
 * @mutant s/t, 0xA0u, 0/t, 0xA1u, 0/
 * @mutant s/u, 0xB0u, 4/u, 0xB1u, 4/
 * @mutant s/xB0u, 4u, 0xC0/xB0u, 5u, 0xC0/
 * @mutant s/u, 0xC031u, 0/u, 0xC032u, 0/
 * @mutant s/031u, 0u);/031u, 1u);/
 * @mutant s/        sor1_w16(object + 0x54u, 0x14u);/        sor1_w16(object + 0x54u, 0x15u);/
 * @mutant s/    sor1_w16(object + 0x54u, 0x14u);/    sor1_w16(object + 0x54u, 0x15u);/
 * @mutant s/ \^ 1u);/ ^ 2u);/
 * @mutant s/    sor1_w8(object + 1u, sor1_r8(object/    sor1_w8(object - 1u, sor1_r8(object/
 * @mutant s/object + 1u) \^ /object - 1u) ^ /
 * @mutant s/^    sor1_w8(object + 1u, sor1_r8(object + 1u) \^ 1u);$//
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x32u) == 0u) {/
 * @mutant s/        sor1_w16(object + 0x54u, 0x14u);/        sor1_w16(object + 0x56u, 0x14u);/
 * @mutant s/    if (!counted(object + 0x54u)) return;/    if (!counted(object + 0x56u)) return;/
 * @mutant s/    sor1_w16(object + 0x54u, 0x14u);/    sor1_w16(object + 0x56u, 0x14u);/
 * @mutant s/    sor1_w8(object + 1u, sor1_r8(object + 1u/    sor1_w8(object + 3u, sor1_r8(object + 1u/
 * @mutant s/ + 1u) \^/ + 3u) ^/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_78(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C924u, call, "sor1_title_78", 0u)
