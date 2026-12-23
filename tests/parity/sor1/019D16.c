/*
 * $019D16 sor1_vblank: the VBlank handler: no argument, no result. The 68000 moves
 * the address at $FFDCD0 along the packed bytes; the native code wants the stream's own, as in
 * 008510.c, and the bytes of D-141 are left out.
 *
 * @interrupt
 * @dead $FFDCD0 $FFDCD3
 * @dead $FFDD10 $FFDD27
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFA00 00 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFFA5A 01 --set8 FFFB64 93 --set8 FFFB65 00 --set8 FFFB66 94 --set8 FFFB67 02 --set8 FFFB68 96 --set8 FFFB69 AF --set8 FFFB6A 95 --set8 FFFB6B 00 --set8 FFFB6C 97 --set8 FFFB6D 7F --set8 FFFB6E 7C --set8 FFFB6F 00 --set8 FFFB70 00 --set8 FFFB71 82
 * @sweep FFFF00 0 0 --set8 FFFA00 02 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 02 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 01 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 00 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 40 --set8 FFFA19 05 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 00 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 40 --set8 FFFA19 04 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 00 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 40 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 00 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 BF --set8 FFFA19 05 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 FF --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 FF --set8 FFFF06 00 --set8 FFFF07 01 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 02 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 02 --set8 FFFA0E 01 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 02 --set8 FFFA0E 02 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 02 --set8 FFFA0E 03 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 02 --set8 FFFA0E 04 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 03 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFF914 00 --set8 FFF915 00 --set8 FFF916 00 --set8 FFF917 00 --set8 FFF926 00 --set8 FFF927 00
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 03 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFF914 40 --set8 FFF915 00 --set8 FFF916 00 --set8 FFF917 03 --set8 FFF918 12 --set8 FFF919 34 --set8 FFF926 00 --set8 FFF927 00
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 03 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFF914 00 --set8 FFF915 00 --set8 FFF916 00 --set8 FFF917 00 --set8 FFF926 50 --set8 FFF927 00 --set8 FFF928 12 --set8 FFF929 34
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 04 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFFA50 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA4F 00
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 04 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFFA50 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA4F 02
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 04 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFFA50 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA4F 00 --set8 FFF500 01
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFF500 01
 * @sweep FFFF00 0 0 --set8 FFFA00 01 --set8 FFFF06 00 --set8 FFFF07 00 --set8 FFFA0E 00 --set8 FFFA01 00 --set8 FFFF44 00 --set8 FFFA19 00 --set8 FFFB06 00 --set8 FFFB07 02 --set8 FFE00E 00 --set8 FFE00F 11 --set8 FFE10E 00 --set8 FFE10F 22 --set8 FFFB1C D8 --set8 FFFB1D 00
 * @mutant s/frame != 0u) {/frame != 2u) {/
 * @mutant s/0xFFFA00u, 0u/0xFFFA00u, 1u/
 * @mutant s/(void)sor1_dev_read(VDP_CTRL, 2u);//
 * @mutant s/frame != 2u) {/frame != 0u) {/
 * @mutant s/0x40000010u, 4u/0x40000010u, 2u/
 * @mutant s/VDP_DATA, sor1_r16(PLANE_A + 0x0Eu)/VDP_DATA, sor1_r16(PLANE_A + 0x0Cu)/
 * @mutant s/VDP_DATA, sor1_r16(PLANE_B + 0x0Eu)/VDP_DATA, sor1_r16(PLANE_B + 0x0Cu)/
 * @mutant s/colours \& 0xFEu/colours/
 * @mutant s/(colours \& 1u) != 0u/(colours \& 1u) == 0u/
 * @mutant s/0x93409400u/0x93409401u/
 * @mutant s/0x96FAu/0x96FBu/
 * @mutant s/0xC0000080u/0xC0200080u/
 * @mutant s/part == 1u) dma/part == 5u) dma/
 * @mutant s/part == 2u) dma/part == 6u) dma/
 * @mutant s/part == 3u) dma/part == 7u) dma/
 * @mutant s/part == 4u) dma/part == 8u) dma/
 * @mutant s/0x9680u, 0x7340/0x9681u, 0x7340/
 * @mutant s/0x968Bu/0x968Cu/
 * @mutant s/0x93109403u/0x93109404u/
 * @mutant s/0x9510u/0x9511u/
 * @mutant s/0x9683u/0x9684u/
 * @mutant s/0x9696u/0x9697u/
 * @mutant s/0x46200080u/0x46400080u/
 * @mutant s/0x96AFu/0x96AEu/
 * @mutant s/0x7C000082u/0x7C000083u/
 * @mutant s/0x78000082u/0x78000083u/
 * @mutant s/0x96EDu/0x96EEu/
 * @mutant /^static void dma/,/^}/s/0x977Fu/0x977Eu/
 * @mutant /^static void dma/,/^}/s/^    sor1_w32(0xFFFC00u, command);$//
 * @mutant /^void sor1_vblank(/,/^}/s/^                sor1_planes_vblank();$//
 * @mutant /^void sor1_vblank(/,/^}/s/^                    sor1_players_cells();$//
 * @mutant /^void sor1_vblank(/,/^}/s/^                    sor1_dma_waiting();$//
 * @mutant /^void sor1_vblank(/,/^}/s/^                    sor1_select_send();$//
 * @mutant s/0xFFF914u, 0u/0xFFF914u, 1u/
 * @mutant s/VDP_CTRL, cell, 4u/VDP_CTRL, cell, 2u/
 * @mutant s/0xFFF918u/0xFFF91Au/
 * @mutant s/0xFFF926u, 0u/0xFFF926u, 1u/
 * @mutant s/VDP_CTRL, 3u, 2u/VDP_CTRL, 2u, 2u/
 * @mutant s/0xFFF928u/0xFFF92Au/
 * @mutant /^void sor1_vblank(/,/^}/{/} else {/,/}/s/^                    sor1_scores_send();$//;}
 * @mutant /^void sor1_vblank(/,/^}/s/^                    sor1_bonus_lines();$//
 * @mutant /^void sor1_vblank(/,/^}/s/^                    sor1_bonus_send();$//
 * @mutant /^void sor1_vblank(/,/^}/s/0x70000083u/0x70000082u/
 * @mutant /^void sor1_vblank(/,/^}/s/^                    sor1_stage_send();$//
 * @mutant /^void sor1_vblank(/,/^}/{/scene == 0u) {/,/^                }/s/^                    sor1_panel_send();$//;}
 * @mutant s/if (wait != 0u) //
 * @mutant s/wait - 1u/wait - 2u/
 * @mutant s/0xFFFB08u) + 1u/0xFFFB08u) + 2u/
 * @mutant /^void sor1_vblank(/,/^}/s/^        sor1_pads_read();$//
 * @mutant /^void sor1_vblank(/,/^}/s/^        sor1_nemesis_send();$//
 * @mutant s/0xFFFF44u) \& 0x40u/0xFFFF44u) \& 0xC0u/
 * @mutant s/0xFFFA19u, 0u, 5u/0xFFFA19u, 1u, 5u/
 * @mutant s/0xFFFA19u, 0u, 5u/0xFFFA19u, 0u, 4u/
 * @mutant s/5u) == 0u) sor1_sound/5u) != 0u) sor1_sound/
 * @mutant /^void sor1_vblank(/,/^}/s/^    sor1_sound_driver(0x072914u);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    const uint32_t at = sor1_r32(0xFFDCD0u) & 0xFFFFFFu;
    uint32_t size, packed;
    for (uint32_t start = at; sor1_r16(0xFFDD28u) != 0u && at - start < 0x4000u; start--) {
        if (sor1_unpacked(start, &size, &packed) == 0) continue;
        if (at - start <= packed + 2u) sor1_w32(0xFFDCD0u, start);
        break;
    }
    sor1_vblank();
    return true;
}

SOR1_PARITY_ENTRY(0x019D16u, call, "sor1_vblank", 0u)
