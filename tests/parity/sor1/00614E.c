/*
 * $00614E sor1_weapon_held_breaks: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD97C 00 --set8 FFD954 00 --set8 FFD909 00 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD954 01 --set8 FFD909 00 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD954 00 --set8 FFD909 00 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD954 00 --set8 FFD909 02 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 02 --set8 FFD954 00 --set8 FFD909 FD --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFCD00 00 --set8 FFCD80 00 --set8 FFCE00 00 --set8 FFCE80 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD954 00 --set8 FFD909 00 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD954 00 --set8 FFD909 00 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 00 --set8 FFD000 01 --setreg A0 FFFFD900
 * @mutant s/object + 0x54u) == 0u) {/object + 0x54u) != 9u) {/
 * @mutant s/if (sor1_r8(object + 0x7Cu) != 0u \&\& /if (/
 * @mutant s/0x54u, 1u/0x54u, 2u/
 * @mutant s/0x0006FCAEu/0x0006FCB0u/
 * @mutant s/sor1_sound_queue(0xC0u)/sor1_sound_queue(0xC1u)/
 * @mutant s/i < 6u/i < 4u/
 * @mutant s/made, 0x1Eu/made, 0x1Du/
 * @mutant s/(speeds + 6)/(speeds + 4)/
 * @mutant s/!= 0u ? x : (uint16_t)-x/!= 0u ? (uint16_t)-x : x/
 * @mutant s/^    sor1_weapon_held(object);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_held_breaks(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00614Eu, call, "sor1_weapon_held_breaks", 0u)
