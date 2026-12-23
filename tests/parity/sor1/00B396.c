/*
 * $00B396 sor1_bounce_away: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 10 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD958 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD958 01 --set8 FFD910 01 --set8 FFD911 23 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 80 --set8 FFD917 00 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD91A 40 --set8 FFD91B 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 00 --set8 FFD919 10 --set8 FFD91A 00 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 01 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 00 --set8 FFD919 10 --set8 FFD91A 00 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 03 --set8 FFD926 43 --set8 FFD927 21 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 00 --set8 FFD919 10 --set8 FFD91A 00 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 FF --set8 FFD925 F9 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 00 --set8 FFD919 10 --set8 FFD91A 00 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 01 --set8 FFD919 20 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 01 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 01 --set8 FFD919 20 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 03 --set8 FFD926 43 --set8 FFD927 21 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 01 --set8 FFD919 20 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 FF --set8 FFD925 F9 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 01 --set8 FFD919 20 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 0F --set8 FFD919 F0 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 00 --set8 FFD927 01 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 0F --set8 FFD919 F0 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 00 --set8 FFD925 03 --set8 FFD926 43 --set8 FFD927 21 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 0F --set8 FFD919 F0 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD924 FF --set8 FFD925 F9 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD962 00 --set8 FFD963 00 --set8 FFD964 C0 --set8 FFD965 00 --set8 FFD918 0F --set8 FFD919 F0 --set8 FFD91A 80 --set8 FFD91B 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 00 --set8 FFD917 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD910 01 --set8 FFD911 23 --set8 FFD912 80 --set8 FFD913 00 --set8 FFD914 00 --set8 FFD915 50 --set8 FFD916 80 --set8 FFD917 00 --set8 FFD918 00 --set8 FFD919 60 --set8 FFD91A 40 --set8 FFD91B 00 --set8 FFC000 00 --set8 FFC001 00 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/te == 1u/te != 1u/
 * @mutant s/x58u) == 0u) r/x58u) != 0u) r/
 * @mutant s/    if (state == 2u) {/    if (state != 2u) {/
 * @mutant s/d) == 0u/d) != 0u/
 * @mutant s/ed > 0x/ed >= 0x/
 * @mutant s/at <= 0x/at < 0x/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/        flags_on(object, 0x40u);/        flags_on(object, 0x41u);/
 * @mutant s/t, 0x06FB5Au, 0/t, 0x6FB5Bu, 0/
 * @mutant s/B5Au, 0u);/B5Au, 1u);/
 * @mutant s/te == 1u) {/te == 2u) {/
 * @mutant s/x58u) == 0u) return;/x58u) == 1u) return;/
 * @mutant s/u, 0xFFFFF800u);/u, 0xFFFFF801u);/
 * @mutant s/u, 0xA000u);/u, 0xA001u);/
 * @mutant s/u, 0xFFF90000u);/u, 0xFFF90001u);/
 * @mutant s/u, 0xC000u);/u, 0xC001u);/
 * @mutant s/        set_state(object, 2u);/        set_state(object, 3u);/
 * @mutant s/    if (state == 2u) {/    if (state == 3u) {/
 * @mutant s/d) == 0u) {/d) == 1u) {/
 * @mutant s/x1Au, 0u);/x1Au, 1u);/
 * @mutant s/ > 0x10000) {/ > 0x10001) {/
 * @mutant s/bject + 0x24u, 0u - (uint32_t)((/bject + 0x24u, 1u - (uint32_t)((/
 * @mutant s/t, 2u, 0/t, 3u, 0/
 * @mutant s/u, 0x0Bu);/u, 0xCu);/
 * @mutant s/p, 0u, &/p, 1u, \&/
 * @mutant s/ = 0x10u; a/ = 0x11u; a/
 * @mutant s/+= 4u) s/+= 5u) s/
 * @mutant s/eed + sor/eed - sor/
 * @mutant s/ + 0x24u, 0u - (uint32_t)((/ + 0x24u, 0u + (uint32_t)((/
 * @mutant s/ade + at,/ade - at,/
 * @mutant s/ect + at)/ect - at)/
 * @mutant s/^        sor1_state_next_0(object, 0x06FB5Au, 0u);$//
 * @mutant s/^        sor1_w32(object + 0x1Cu, 0xFFFFF800u);$//
 * @mutant s/^        sor1_w32(object + 0x20u, 0xA000u);$//
 * @mutant s/^        sor1_w32(object + 0x24u, 0xFFF90000u);$//
 * @mutant s/^        sor1_w32(object + 0x62u, 0xC000u);$//
 * @mutant s/^            sor1_w32(object + 0x24u, speed + sor1_r32(object + 0x62u));$//
 * @mutant s/^        sor1_w16(object + 0x18u, ground);$//
 * @mutant s/^        sor1_w16(object + 0x1Au, 0u);$//
 * @mutant s/^            sor1_w32(object + 0x24u, 0u - (uint32_t)((int32_t)speed >> 1));$//
 * @mutant s/^    (void)sor1_object_find(group, 0u, &made);$//
 * @mutant s/^    sor1_w8(made, type);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x58u) =/ + 0x5Au) =/
 * @mutant s/ect + 0x1Cu, 0xFF/ect + 0x1Eu, 0xFF/
 * @mutant s/ect + 0x20u, 0xA0/ect + 0x22u, 0xA0/
 * @mutant s/object + 0x24u, 0xFFF90/object + 0x26u, 0xFFF90/
 * @mutant s/ect + 0x62u, 0xC0/ect + 0x64u, 0xC0/
 * @mutant s/ = sor1_r32(object + 0x24u);/ = sor1_r32(object + 0x26u);/
 * @mutant s/ect + 0x24u, spee/ect + 0x26u, spee/
 * @mutant s/eed + sor1_r32(object + 0x62u));/eed + sor1_r32(object + 0x64u));/
 * @mutant s/ + 0x18u, g/ + 0x1Au, g/
 * @mutant s/ + 0x1Au, 0/ + 0x1Cu, 0/
 * @mutant s/   sor1_w32(object + 0x24u, 0u - (uint32_t)((in/   sor1_w32(object + 0x26u, 0u - (uint32_t)((in/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_bounce_away(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B396u, call, "sor1_bounce_away", 0u)
