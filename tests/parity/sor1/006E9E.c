/*
 * $006E9E sor1_blower: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 00 --set8 FFE01E 02 --set8 FFE01F C0 --set8 FFFA54 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 00 --set8 FFE01E 02 --set8 FFE01F BF --set8 FFFA54 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 00 --set8 FFE01E 03 --set8 FFE01F 00 --set8 FFFA54 00 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 04 --set8 FFE01E 09 --set8 FFE01F C0 --set8 FFFA54 00 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 04 --set8 FFE01E 09 --set8 FFE01F BF --set8 FFFA54 00 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 05 --set8 FFE01E 10 --set8 FFE01F 00 --set8 FFFA54 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD960 00 --set8 FFD961 01 --set8 FFE01E 08 --set8 FFE01F 00 --set8 FFFA54 00 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD962 00 --set8 FFD963 01 --set8 FFE01E 03 --set8 FFE01F 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD962 00 --set8 FFD963 02 --set8 FFE01E 03 --set8 FFE01F 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD962 00 --set8 FFD963 01 --set8 FFE01E 03 --set8 FFE01F 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD962 00 --set8 FFD963 02 --set8 FFE01E 03 --set8 FFE01F 00 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --set8 FFCF00 00 --set8 FFCF80 00 --set8 FFD000 00 --set8 FFD080 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD962 00 --set8 FFD963 01 --set8 FFFA54 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD962 00 --set8 FFD963 02 --set8 FFFA54 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD962 00 --set8 FFD963 01 --set8 FFCD00 00 --set8 FFCD10 77 --set8 FFCD11 77 --set8 FFCD18 77 --set8 FFCD19 77 --set8 FFCD80 00 --set8 FFCD90 77 --set8 FFCD91 77 --set8 FFCD98 77 --set8 FFCD99 77 --setreg A0 FFFFD900
 * @mutant / sor1_blower(/,/^}/s/case 0u: blower_start(object); break;/case 0u: blower_wait(object); break;/
 * @mutant / sor1_blower(/,/^}/s/case 1u: blower_wait(object); break;/case 1u: blower_more(object); break;/
 * @mutant / sor1_blower(/,/^}/s/case 2u: blower_more(object); break;/case 2u: blower_pause(object); break;/
 * @mutant / sor1_blower(/,/^}/s/case 3u: blower_more(object); break;/case 3u: blower_pause(object); break;/
 * @mutant / sor1_blower(/,/^}/s/case 4u: blower_pause(object); break;/case 4u: blower_again(object); break;/
 * @mutant / sor1_blower(/,/^}/s/case 5u: blower_again(object); break;/case 5u: blower_pause(object); break;/
 * @mutant s/bits_set(object, 0x4Bu)/bits_set(object, 0x4Au)/
 * @mutant s/next_0(object, 0x06D32Eu/next_0(object, 0x06D2E6u/
 * @mutant s/i < 4u \&\&/i < 3u \&\&/
 * @mutant s/0x62u, 8u/0x62u, 9u/
 * @mutant s/sor1_w8(made, 0x12u)/sor1_w8(made, 0x13u)/
 * @mutant s/(sor1_be16(from) + right)/(sor1_be16(from))/
 * @mutant s/0x14u, sor1_be16(from + 2)/0x14u, sor1_be16(from + 4)/
 * @mutant s/0x18u, sor1_be16(from + 4)/0x18u, sor1_be16(from + 2)/
 * @mutant s/from\[7\]/from[6]/
 * @mutant s/0x006F3Eu/0x006F40u/
 * @mutant s/(place \& 0x8000u) != 0u/(place \& 0x8000u) == 1u/
 * @mutant s/right < place/right <= place/
 * @mutant s/add16(object + 0x60u, 1u)/add16(object + 0x60u, 2u)/
 * @mutant s/0xFFFA54u, 1u/0xFFFA54u, 2u/
 * @mutant s/0x62u, 0x40u/0x62u, 0x41u/
 * @mutant s/0xFFFA54u, 0u/0xFFFA54u, 1u/
 * @mutant s/+ 0x140u)/+ 0x141u)/
 * @mutant s/if (count16(object + 0x62u)) blower_send/if (!count16(object + 0x62u)) blower_send/
 * @mutant s/^    if (!count16(object + 0x62u)) return;/    if (count16(object + 0x62u)) return;/
 * @mutant s/^        sor1_w16(made + 0x10u, .*$//
 * @mutant s/^        sor1_w16(made + 0x18u, .*$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_blower(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006E9Eu, call, "sor1_blower", 0u)
