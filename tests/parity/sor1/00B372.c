/*
 * $00B372 sor1_object_33b: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 FF --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 00 --set8 FFD959 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 00 --set8 FFD959 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 10 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 11 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 01 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 7F --set8 FFD959 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD901 20 --set8 FFD904 00 --set8 FFD905 03 --set8 FFD906 4B --set8 FFD907 94 --set8 FFD908 00 --set8 FFD909 02 --set8 FFD90A 03 --set8 FFD958 80 --set8 FFD959 00 --setreg A0 FFFFD900
 * @mutant s/ed != 0u/ed == 0u/
 * @mutant s/x58u) == 0u) r/x58u) != 0u) r/
 * @mutant s/& 2u) != 0u ? /\& 2u) == 0u ? /
 * @mutant s/u) >= 0x/u) > 0x/
 * @mutant s/ & 0xDEu) |/ \& 0xDFu) |/
 * @mutant s/t, 0x034B94u, 0/t, 0x34B95u, 0/
 * @mutant s/u, 0x2343u);/u, 0x2344u);/
 * @mutant s/ed != 0u ? 0x0/ed != 1u ? 0x0/
 * @mutant s/ : 0x0Eu);/ : 0xFu);/
 * @mutant s/x58u) == 0u) return;/x58u) == 1u) return;/
 * @mutant s/u) != 0u ? 0x1/u) != 1u ? 0x1/
 * @mutant s/ : 0x12u);/ : 0x13u);/
 * @mutant s/u, 0x23FEu);/u, 0x23FFu);/
 * @mutant s/ : 0x1Cu);/ : 0x1Du);/
 * @mutant s/6(object + 0x58u, 0u);/6(object + 0x58u, 1u);/
 * @mutant s/r8(object + 1u) & 0xD/r8(object - 1u) \& 0xD/
 * @mutant s/object + 4u), (/object - 4u), (/
 * @mutant s/ect + 8u,/ect - 8u,/
 * @mutant s/^        sor1_state_next_2(object, 0x034B94u, 0x225Cu);$//
 * @mutant s/^        sor1_animation_start(object, sor1_r32(object + 4u), asked != 0u ? 0x0Cu : 0x0Eu);$//
 * @mutant s/^        sor1_animation_start(object, sor1_r32(object + 4u), (sor1_r16(object + 8u) & 2u) != 0u ? 0x10u : 0x12u);$//
 * @mutant s/^        sor1_w16(object + 8u, sor1_r8(object + 0x58u) >= 0x80u ? 0x1Eu : 0x1Cu);$//
 * @mutant s/ + 0x30u)) / + 0x32u)) /
 * @mutant s/object + 1u) & 0xDEu/object + 3u) \& 0xDEu/
 * @mutant s/object + 0x0Eu, 0x2343u/object + 0x10u, 0x2343u/
 * @mutant s/ect + 4u), ask/ect + 6u), ask/
 * @mutant s/ + 0x58u) =/ + 0x5Au) =/
 * @mutant s/ect + 8u) & 2u/ect + 10u) \& 2u/
 * @mutant s/object + 0x0Eu, 0x23FEu/object + 0x10u, 0x23FEu/
 * @mutant s/ + 0x58u) >/ + 0x5Au) >/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_33b(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B372u, call, "sor1_object_33b", 0u)
