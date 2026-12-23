/*
 * $00D210 sor1_story_scene_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 00 --set8 000068 00 --set8 000069 00 --set8 000001 F0 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 01 --set8 000068 04 --set8 000069 00 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 01 --set8 000068 04 --set8 000069 02 --set8 FFF420 0E --set8 FFF421 86 --set8 FFF422 02 --set8 FFF423 46 --set8 FFF43E 00 --set8 FFF43F E0 --set8 FFF4A0 08 --set8 FFF4A1 AA --set8 FFF4A2 0A --set8 FFF4A3 CE --set8 FFF4BE 02 --set8 FFF4BF 46
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 02 --set8 FF5E00 11 --set8 FF61FF 22 --set8 FFF400 33 --set8 FFF47F 44 --set8 FFF4FF 55 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000030 03
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 01 --set8 000030 01 --set8 FF5E00 11 --set8 FF61FF 22 --set8 FFF400 33 --set8 FFF47F 44 --set8 FFF4FF 55 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 01 --set8 000030 00 --set8 FF5E00 11 --set8 FF61FF 22 --set8 FFF400 33 --set8 FFF47F 44 --set8 FFF4FF 55 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 000066 01 --set8 000067 01 --set8 000030 01 --set8 000068 00 --set8 000069 00
 * @mutant s/x66u) == 0u) s/x66u) != 0u) s/
 * @mutant s/ap > 1u/ap >= 1u/
 * @mutant s/u) == 0u) stat/u) == 1u) stat/
 * @mutant s/) == 0u) state_set(object, 2u);/) == 0u) state_set(object, 3u);/
 * @mutant s/        flags_set(object, 1u);/        flags_set(object, 2u);/
 * @mutant s/ps_set(object, 2u);/ps_set(object, 3u);/
 * @mutant s/        state_set(object, 1u);/        state_set(object, 2u);/
 * @mutant s/t, 1u, -/t, 2u, -/
 * @mutant s/, -1, 0u); ret/, -1, 1u); ret/
 * @mutant s/ar(0u);/ar(1u);/
 * @mutant s/L, 0x9003u, 2/L, 0x9004u, 2/
 * @mutant s/003u, 2u);/003u, 3u);/
 * @mutant s/t, 3u);/t, 4u);/
 * @mutant s/ = 7u; m/ = 8u; m/
 * @mutant s/ > 1u; m/ > 2u; m/
 * @mutant s/p, 0x814Du, 0/p, 0x814Eu, 0/
 * @mutant s/u, 0x01000000u);/u, 0x1000001u);/
 * @mutant s/^        sor1_palette_line_clear(0u);$//
 * @mutant s/^        sor1_dev_write(VDP_CTRL, 0x9003u, 2u);$//
 * @mutant s/^    sor1_w8(object + 0x69u, steps);$//
 * @mutant s/ + 0x66u) =/ + 0x68u) =/
 * @mutant s/    switch (sor1_r8(object + 0x30u)) {/    switch (sor1_r8(object + 0x32u)) {/
 * @mutant s/    sor1_w8(object + 0x68u, steps);/    sor1_w8(object + 0x6Au, steps);/
 * @mutant s/object + 0x69u, steps);/object + 0x6Bu, steps);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_scene_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D210u, call, "sor1_story_scene_end", 0u)
