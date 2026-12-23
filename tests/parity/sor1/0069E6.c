/*
 * $0069E6 sor1_pickup_give: the pick-up A0, the player A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD950 00 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD950 00 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFD950 01 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD950 01 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFD950 02 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD950 02 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFD950 03 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD950 03 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFD950 04 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD950 04 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFD950 05 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFD950 05 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB8B2 00 --set8 FFB8B3 10 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 09 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 00 --set8 FFFF20 01 --set8 FFFF21 02 --set8 FFFF22 00 --set8 FFFF23 03 --set8 FFFF24 04 --set8 FFFF25 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900 --setreg A1 FFFFB880
 * @mutant s/? 0x50u : 0x14u/? 0x50u : 0x15u/
 * @mutant s/? 0x50u : 0x14u/? 0x30u : 0x14u/
 * @mutant s/0xBBu/0xBCu/
 * @mutant s/0xBEu/0xBFu/
 * @mutant s/? 0xFFFF21u : 0xFFFF24u/? 0xFFFF24u : 0xFFFF24u/
 * @mutant s/? 0xFFFF21u : 0xFFFF24u/? 0xFFFF21u : 0xFFFF21u/
 * @mutant s/? 0xFFFF22u : 0xFFFF25u/? 0xFFFF25u : 0xFFFF25u/
 * @mutant s/? 0xFFFF22u : 0xFFFF25u/? 0xFFFF22u : 0xFFFF22u/
 * @mutant s/? 0xFFFF0Cu : 0xFFFF14u/? 0xFFFF14u : 0xFFFF14u/
 * @mutant s/? 0xFFFF0Cu : 0xFFFF14u/? 0xFFFF0Cu : 0xFFFF0Cu/
 * @mutant s/? 0x0Eu : 0x0Au/? 0x0Au : 0x0Au/
 * @mutant s/? 0x0Eu : 0x0Au/? 0x0Eu : 0x0Eu/
 * @mutant s/^        sor1_pickup_sound();//
 * @mutant s/^        sor1_panel_counts(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_pickup_give(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0069E6u, call, "sor1_pickup_give", 0u)
