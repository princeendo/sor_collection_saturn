/*
 * $006A66 sor1_untaken_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD951 01 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 03 --set8 FFD911 A0 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 03 --set8 FFD911 A1 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 03 --set8 FFD911 9F --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 02 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 05 --set8 FFD911 68 --set8 FFFF03 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 05 --set8 FFD911 69 --set8 FFFF03 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFFF03 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 00 --set8 FFE003 40 --set8 FFD910 FF --set8 FFD911 F0 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFE002 04 --set8 FFE003 00 --set8 FFD910 05 --set8 FFD911 69 --set8 FFFF03 06 --setreg A0 FFFFD900
 * @mutant s/0x51u) != 1u) sor1/0x51u) == 0u) sor1/
 * @mutant s/== 7u ?/== 6u ?/
 * @mutant s/0x168u) >= x/0x168u) > x/
 * @mutant s/0x60u) < x/0x60u) <= x/
 * @mutant s/^    sor1_container_end(object);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_untaken_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006A66u, call, "sor1_untaken_end", 0u)
