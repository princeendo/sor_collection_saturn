/*
 * $01FD6E sor2_kind32_hop_back_state: kind $32 in A2, from its state
 * table (the pass reads no register it leaves); work RAM is compared.
 * No M2.2a route runs it: 1p-kind32-idle-vault idles in Stage 8, where a
 * kind $32 grabs the player, and after the hold ($01FCFC) it hops back.
 * The sweeps step the frame +$18 from 0 to 5 facing either way, and set
 * the animation's end (+$1E bit 0).
 *
 * @route 1p-kind32-idle-vault
 * @from 169600
 * @every 4
 * @sweep 18 0 5 --set8 18 00 --set8 19 00 --max 32
 * @sweep 18 0 5 --set8 18 00 --set8 19 00 --or8 0F 01 --max 32
 * @sweep 1E 0 0 --or8 1E 01 --max 32
 * @mutant s/HOP_X = 0x00018000u/HOP_X = 0x00010000u/
 * @mutant s/HOP_BACK_X = 0x00030000u/HOP_BACK_X = 0x00020000u/
 * @mutant s/if (frame > 4u) return;/if (frame > 3u) return;/
 * @mutant s/if (frame != 1u) {/if (frame != 2u) {/
 * @mutant s/HOP_GRAVITY = 0x00004000u/HOP_GRAVITY = 0x00008000u/
 * @mutant s/sor2_kind32_free_again(self);//
 * @mutant s/OBJ_FLAGS_DE) \& ~0x01u/OBJ_FLAGS_DE) \& ~0x02u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_hop_back_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FD6Eu, call, "sor2_kind32_hop_back_state", 2u)
