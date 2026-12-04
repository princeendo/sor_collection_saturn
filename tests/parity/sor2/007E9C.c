/*
 * $007E9C sor2_player_enter: the player in A2. Its callers read no
 * register it leaves; work RAM and the VDP port writes are compared.
 *
 * Only two calls on the route (both players dropping in at the start), so
 * sweeps force: lives -1 and 0 (the blanked panel); every kind; the
 * duel ($FFFC18 = 2); stages 4 and 8 with every area (the X offsets).
 *
 * @every 1
 * @sweep 82 -2 1 --set8 82 00 --set8 83 00
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00
 * @sweep FFFC18 0 3 --set8 FFFC18 00 --set8 FFFC19 00
 * @sweep FFFC44 0 10 --step 2 --set8 FFFC44 00 --set8 FFFC45 00 --set8 FFFC42 00 --set8 FFFC43 04
 * @sweep FFFC44 0 10 --step 2 --set8 FFFC44 00 --set8 FFFC45 00 --set8 FFFC42 00 --set8 FFFC43 08
 * @sweep FFFC42 0 10 --step 2 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 08
 * @sweep FFFC42 0 10 --step 2 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 06
 * @mutant s/OBJ_LIVES) < 0/OBJ_LIVES) <= 0/
 * @mutant s/x = (uint16_t)(x + 0x40u)/x = (uint16_t)(x + 0x20u)/
 * @mutant s/AREA) == 6u/AREA) == 8u/
 * @mutant s/STAGE) == 4u/STAGE) == 6u/
 * @mutant s/0x87D187DAu/0x87D187D9u/
 * @mutant s/(uint16_t)(i + 4u)/(uint16_t)(i + 6u)/
 * @mutant s/cmd += 0x00800000u/cmd += 0x00400000u/
 * @mutant s/i < 17u/i < 16u/
 * @mutant s/0x00060000u, 4u/0x00060000u, 3u/
 * @mutant s/y = 0xC8u/y = 0xD8u/
 * @mutant s/OBJ_1E, 0x9Cu/OBJ_1E, 0x9Du/
 * @mutant s/(sy + sor2_r16(self + OBJ_HEIGHT))/(sy)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_enter(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x007E9Cu, call, "sor2_player_enter", 2u)
