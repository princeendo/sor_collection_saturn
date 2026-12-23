/*
 * $00BA82 sor1_type_step: the object A0, the text A1, the place D0, what to add D2, the row D3, D7 not 0 to erase. No result.
 *
 * @sweep FFFF00 0 0 --set8 FF9000 00 --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 00 --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 01 --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 01 --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 7F --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 7F --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 FF --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 FF --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 FE --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 FE --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 FD --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 FD --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 FC --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 FC --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 8000 --setreg D3 80 --setreg D7 1
 * @sweep FFFF00 0 0 --set8 FF9000 05 --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 C100 --setreg D2 8000 --setreg D3 80 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FF9000 05 --set8 FFD95A 01 --set8 FFD95B 23 --set8 FFD950 12 --set8 FFD951 34 --set8 FFD952 E4 --set8 FFD953 86 --set8 FFD958 03 --set8 FFD95E 00 --set8 FFD95F 00 --set8 FFD960 00 --set8 FFD961 00 --setreg A0 FFFFD900 --setreg A1 FFFF9000 --setreg D0 E606 --setreg D2 31 --setreg D3 80 --setreg D7 0
 * @mutant s/de >= 0)/de > 0)/
 * @mutant s/se || co/se \&\& co/
 * @mutant s/de == 0 /de != 0 /
 * @mutant s/de == -2/de != -2/
 * @mutant s/de == -3/de != -3/
 * @mutant s/de == -4/de != -4/
 * @mutant s/ct + 0x58u, 1u);/ct + 0x58u, 2u);/
 * @mutant s/ct + 0x58u, 2u);/ct + 0x58u, 3u);/
 * @mutant s/8u) + 1u);/8u) + 2u);/
 * @mutant s/ode + add/ode - add/
 * @mutant s/ace + 2u)/ace - 2u)/
 * @mutant s/8u) + 1u)/8u) - 1u)/
 * @mutant s/2u) + row/2u) - row/
 * @mutant s/ext + 1u)/ext - 1u)/
 * @mutant s/^        sor1_cell_send(place, erase || code == 0 ? sor1_r16(object + 0x5Au) : (uint16_t)(code + add));$//
 * @mutant s/^        sor1_w8(object + 0x58u, 1u);$//
 * @mutant s/^        sor1_w8(object + 0x58u, 2u);$//
 * @mutant s/^        sor1_w16(object + 0x52u, place);$//
 * @mutant s/^    sor1_w16(object + 0x50u, place);$//
 * @mutant s/^    sor1_w32(object + 0x5Eu, text + 1u);$//
 * @mutant s/ + 0x5Au) :/ + 0x5Cu) :/
 * @mutant s/ + 2u);/ + 4u);/
 * @mutant s/ect + 0x58u, 1u);/ect + 0x5Au, 1u);/
 * @mutant s/ect + 0x58u, 2u);/ect + 0x5Au, 2u);/
 * @mutant s/ + 0x58u, s/ + 0x5Au, s/
 * @mutant s/ + 0x58u) +/ + 0x5Au) +/
 * @mutant s/ + 0x52u) +/ + 0x54u) +/
 * @mutant s/ + 0x52u, p/ + 0x54u, p/
 * @mutant s/ + 0x50u, p/ + 0x52u, p/
 * @mutant s/ + 0x5Eu, t/ + 0x60u, t/
 * @mutant s/ext + 1u);/ext + 3u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_type_step(in->a[0], in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[2], (uint16_t)in->d[3], (uint16_t)in->d[7] != 0u);
    return true;
}

SOR1_PARITY_ENTRY(0x00BA82u, call, "sor1_type_step", 0u)
