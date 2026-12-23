/*
 * $0114DA sor1_stage_send: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFFA18 00 --set8 FFFB1C 00 --set8 FFFB1D 00 --set8 FFED80 00 --set8 FFED81 00
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFFA18 01 --set8 FFFB1C 00 --set8 FFFB1D 00 --set8 FFED80 00 --set8 FFED81 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFFA18 FE --set8 FFFB1C D8 --set8 FFFB1D 00 --set8 FFED80 00 --set8 FFED81 00
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFFA18 FF --set8 FFFB1C D9 --set8 FFFB1D 00 --set8 FFED80 00 --set8 FFED81 00 --set8 FF8000 41 --set8 FF8001 00 --set8 FF8002 00 --set8 FF8003 03 --set8 FF8004 00 --set8 FF8005 01 --set8 FF8006 00 --set8 FF8007 01 --set8 FF8008 11 --set8 FF8009 11 --set8 FF800A 22 --set8 FF800B 22 --set8 FF800C 33 --set8 FF800D 33 --set8 FF800E 44 --set8 FF800F 44
 * @sweep FFFF00 0 0 --set8 FFDE0E 01 --set8 FFFB1C 00 --set8 FFFB1D 00
 * @sweep FFFF00 0 0 --set8 FFDE0E 00 --set8 FFDE02 00 --set8 FFDE03 00 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --set8 FFDEA0 00 --set8 FFDEA1 00 --set8 FFDEA2 00 --set8 FFDEA3 00 --set8 FFFA18 00 --set8 FFFB1C 00 --set8 FFFB1D 00 --set8 FFED80 00 --set8 FFED81 01 --set8 FFED84 FF --set8 FFED85 FF --set8 FFED86 D8 --set8 FFED87 00 --set8 FFED88 00 --set8 FFED89 02 --set8 FFED8A 00 --set8 FFED8B 01 --set8 FFED8C 71 --set8 FFED8D 00
 * @mutant s/^    sor1_boxes_send();$//
 * @mutant s/(flags \& 1u) != 0u/(flags \& 2u) != 0u/
 * @mutant s/flags \& 0xFEu/flags/
 * @mutant s/sor1_tilemaps(4u)/sor1_tilemaps(3u)/
 * @mutant s/^    sor1_blocks_send();$//
 * @mutant s/0xFFFB1Cu, 0u/0xFFFB1Cu, 1u/
 * @mutant s/0x6B800003u/0x6B800002u/
 * @mutant s/0x6BC00003u/0x6BC00002u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_stage_send();
    return true;
}

SOR1_PARITY_ENTRY(0x0114DAu, call, "sor1_stage_send", 0u)
