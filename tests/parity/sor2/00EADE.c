/*
 * $00EADE sor2_enemy_cry: the enemy in A2. Its callers read no register
 * it leaves; work RAM ($FFFC4C) and the sound request are compared.
 *
 * @every 1
 * @join-every 1
 * The kind sweep reaches kinds with a cry and kinds without one.
 * @sweep 0C -8 16 --step 2
 * @mutant s/if (voice == 0u) return;/if (voice != 0u) return;/
 * @mutant s/SOUND_CRY = 0x0426u/SOUND_CRY = 0x0427u/
 * @mutant s/sor2_w8(CRY_VOICE, voice);/sor2_w8(CRY_VOICE, (uint8_t)(voice + 1u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_cry(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EADEu, call, "sor2_enemy_cry", 2u)
