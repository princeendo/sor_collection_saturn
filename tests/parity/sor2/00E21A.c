/*
 * $00E21A sor2_place_script: the script position in A4. Its caller
 * ($00DED8) stores A4 at $FFFCCA and reads nothing else; A4 is compared.
 *
 * @every 225
 *
 * Sections are even: the sweeps that move to a later section add 2 or 4
 * to $FFFC44 (the effect objects, flag bit 7, are in later sections).
 * @sweep FFFC22 -512 512 --step 16
 * @sweep FFFC22 -2048 2048 --step 64 --poke FFFC44 2 --max 600
 * @sweep FFFC22 -2048 2048 --step 64 --poke FFFC44 4 --max 600
 * @sweep FFFC22 -512 512 --step 16 --or8 FFF700 01 --or8 FFF780 01 --or8 FFF800 01 --or8 FFF880 01 --or8 FFF900 01 --or8 FFF980 01
 * @mutant s/if (section < rec_section) return rec;/if (section > rec_section) return rec;/
 * @mutant s/screen_x < -0x20/screen_x < -0x40/
 * @mutant s/screen_x > 0x168/screen_x > 0x167/
 * @mutant s/if (!place_object(r)) return rec;/if (!place_object(r)) continue;/
 * @mutant s/for (;; rec += PLACE_RECORD)/for (;; rec += 16u)/
 * @mutant s/sor2_w8(o + 0x33u, r\[0x10\]);/sor2_w8(o + 0x33u, r[0x11]);/
 * @mutant s/sor2_w32(o + 0x5Eu, hi16(sor2_be16(r + 0x08)));/sor2_w32(o + 0x5Eu, hi16(sor2_be16(r + 0x0A)));/
 * @mutant s/(r\[2\] \& 0x80u) != 0u/(r[2] \& 0x40u) != 0u/
 * @mutant s/(r\[2\] \& 0x01u) != 0u/(r[2] \& 0x10u) != 0u/
 * @mutant s/(r\[2\] \& 0x02u) != 0u/(r[2] \& 0x20u) != 0u/
 * @mutant s/(r\[2\] \& 0x04u) != 0u/(r[2] \& 0x08u) != 0u/
 * @mutant s/sor2_w32(o + 0x06u, sor2_r32(o + 0x06u) + hi16(sor2_be16(r + 0x08)));//
 * @mutant s/sor2_w16(o + 0x72u, 3u);/sor2_w16(o + 0x72u, 2u);/
 * @mutant s/sor2_w8(o + 0x1Eu, 0x1Cu);/sor2_w8(o + 0x1Eu, 0x1Du);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_place_script(in->a[4]) == ref->end.a[4];
}

SOR2_PARITY_ENTRY(0x00E21Au, call, "sor2_place_script", 4u)
