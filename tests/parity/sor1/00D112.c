/*
 * $00D112 sor1_story_line_1_up: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 00 --set8 000068 00 --set8 000069 00 --set8 000001 F0 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 01 --set8 000068 04 --set8 000069 00 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 01 --set8 000068 04 --set8 000069 01 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 01 --set8 000068 04 --set8 000069 02 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 01
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 02 --set8 000030 01
 * @sweep FFFF00 0 0 --set8 000066 01 --set8 000067 01 --set8 000030 01
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 00 --set8 000030 01
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) != 0u) {/
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) == 1u) {/
 * @mutant s/        flags_set(object, 1u);/        flags_set(object, 2u);/
 * @mutant s/u, 6u);/u, 7u);/
 * @mutant s/        fade_to(object, 7u);/        fade_to(object, 8u);/
 * @mutant s/        state_set(object, 1u);/        state_set(object, 2u);/
 * @mutant s/  sor1_story_level(object, 1u, 1, 0u);/  sor1_story_level(object, 2u, 1, 0u);/
 * @mutant s/    sor1_story_level(object, 1u, 1, 0u);/    sor1_story_level(object, 1u, 1, 1u);/
 * @mutant s/^        sor1_w8(object + 0x68u, 6u);$//
 * @mutant s/^    sor1_story_level(object, 1u, 1, 0u);$//
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x32u) == 0u) {/
 * @mutant s/ + 0x68u, 6/ + 0x6Au, 6/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_line_1_up(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D112u, call, "sor1_story_line_1_up", 0u)
