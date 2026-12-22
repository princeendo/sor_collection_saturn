/*
 * $002E32 sor1_weapon_animation: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 28 --set8 FFB860 08 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 28 --set8 FFB860 09 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 28 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 28 --set8 FFB860 0B --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 28 --set8 FFB860 0C --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 2B --set8 FFB860 08 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 2B --set8 FFB860 09 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 2B --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 2B --set8 FFB860 0B --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 2B --set8 FFB860 0C --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 30 --set8 FFB860 08 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 30 --set8 FFB860 09 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 30 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 30 --set8 FFB860 0B --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 30 --set8 FFB860 0C --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 24 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 2C --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 01 --set8 FFB809 28 --set8 FFB860 0A --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 34 --set8 FFB860 0B --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB808 00 --set8 FFB809 28 --set8 FFB860 00 --setreg A0 FFFFB800
 * @mutant s/!= 0x28u/!= 0x24u/
 * @mutant s/!= 0x30u/!= 0x34u/
 * @mutant s/weapon == 0x0Au || //
 * @mutant s/ || weapon == 0x0Bu/ || weapon == 0x0Cu/
 * @mutant s/offset + 4u/offset + 2u/
 * @mutant s/(offset \& 0xFFFCu) != 0x28u/(offset \& 0xFCu) != 0x28u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_animation(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002E32u, call, "sor1_weapon_animation", 0u)
