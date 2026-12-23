/*
 * $002FE4 sor1_hold_vault: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 20 --set8 FFB830 60 --set8 FFB858 00 --set8 FFB84A 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 20 --set8 FFB830 65 --set8 FFB858 00 --set8 FFB84A 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 20 --set8 FFB830 66 --set8 FFB858 00 --set8 FFB84A 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 20 --set8 FFB830 67 --set8 FFB858 00 --set8 FFB84A 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 DF --set8 FFB830 60 --set8 FFB858 00 --set8 FFB84A 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/0x20u/0x40u/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/0xA0u/0xA1u/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/>= 0x66u/> 0x66u/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/1u : 0u/2u : 0u/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/1u : 0u/1u : 3u/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/0x80u :/0x82u :/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/: 0x76u/: 0x78u/
 * @mutant /sor1_hold_vault(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_hold_vault(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x002FE4u, call, "sor1_hold_vault", 0u)
