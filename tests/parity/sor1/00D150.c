/*
 * $00D150 sor1_story_scene: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 00 --set8 000001 F0 --set8 FF5E00 11 --set8 FF61FF 22 --set8 FFF400 33 --set8 FFF47F 44 --set8 FFF4FF 55 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 01 --set8 000068 00 --set8 000069 00 --set8 FF5E00 11 --set8 FF61FF 22 --set8 FFF400 33 --set8 FFF47F 44 --set8 FFF4FF 55 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFA01 00 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE10E 22 --set8 FFE10F 22 --set8 FF6200 66
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 02 --set8 000068 04 --set8 000069 00 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 02 --set8 000068 04 --set8 000069 02 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 01
 * @mutant s/ i < 8u/ i <= 8u/
 * @mutant s/        flags_set(object, 1u);/        flags_set(object, 2u);/
 * @mutant s/48u), 2u);/48u), 3u);/
 * @mutant s/     sor1_w8(0xFFFA01u, 1u);/     sor1_w8(0xFFFA01u, 2u);/
 * @mutant s/46u), 2u);/46u), 3u);/
 * @mutant s/        state_set(object, 1u);/        state_set(object, 2u);/
 * @mutant s/L, 0x9011u, 2/L, 0x9012u, 2/
 * @mutant s/011u, 2u);/011u, 3u);/
 * @mutant s/ap(1u, 0/ap(2u, 0/
 * @mutant s/p(1u, 0x20D6u, 0x00/p(1u, 0x20D7u, 0x00/
 * @mutant s/p(1u, 0x20D6u, 0x00800000u);/p(1u, 0x20D6u, 0x800001u);/
 * @mutant s/ap(0u, 0/ap(1u, 0/
 * @mutant s/p(0u, 0x20D6u, 0x00/p(0u, 0x20D7u, 0x00/
 * @mutant s/p(0u, 0x20D6u, 0x00800000u);/p(0u, 0x20D6u, 0x800001u);/
 * @mutant s/00Eu, 0u);/00Eu, 1u);/
 * @mutant s/10Eu, 0u);/10Eu, 1u);/
 * @mutant s/        sor1_w8(object + 0x68u, 4u);/        sor1_w8(object + 0x68u, 5u);/
 * @mutant s/        fade_to(object, 7u);/        fade_to(object, 8u);/
 * @mutant s/     fade_to(object, 15u);/     fade_to(object, 16u);/
 * @mutant s/        state_set(object, 2u);/        state_set(object, 3u);/
 * @mutant s/vel(object, 1u, 1, 0u); re/vel(object, 2u, 1, 0u); re/
 * @mutant s/u, 1, 0u); ret/u, 1, 1u); ret/
 * @mutant s/ < 8u; i/ < 9u; i/
 * @mutant s/ \* 0x80u, 0/ * 0x81u, 0/
 * @mutant s/x80u, 0u);/x80u, 1u);/
 * @mutant s/F5E00u + i \* 0x/F5E00u - i * 0x/
 * @mutant s/^        sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);$//
 * @mutant s/^        sor1_palettes_clear();$//
 * @mutant s/^        sor1_w8(0xFFFA01u, 1u);$//
 * @mutant s/^        sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);$//
 * @mutant s/^        sor1_dev_write(VDP_CTRL, 0x9011u, 2u);$//
 * @mutant s/^        sor1_story_map(1u, 0x20D6u, 0x00800000u);$//
 * @mutant s/^        sor1_story_map(0u, 0x20D6u, 0x00800000u);$//
 * @mutant s/^        sor1_w16(0xFFE00Eu, 0u);$//
 * @mutant s/^        sor1_w16(0xFFE10Eu, 0u);$//
 * @mutant s/    switch (sor1_r8(object + 0x30u)) {/    switch (sor1_r8(object + 0x32u)) {/
 * @mutant s/16(0xFFFF48u), /16(0xFFFF4Au), /
 * @mutant s/       sor1_w8(0xFFFA01u, 1u);/       sor1_w8(0xFFFA03u, 1u);/
 * @mutant s/16(0xFFFF46u), /16(0xFFFF48u), /
 * @mutant s/16(0xFFE00Eu, 0/16(0xFFE010u, 0/
 * @mutant s/16(0xFFE10Eu, 0/16(0xFFE110u, 0/
 * @mutant s/        sor1_w8(object + 0x68u, 4u);/        sor1_w8(object + 0x6Au, 4u);/
 * @mutant s/28(0xFF5E00u + /28(0xFF5E02u + /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_scene(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D150u, call, "sor1_story_scene", 0u)
