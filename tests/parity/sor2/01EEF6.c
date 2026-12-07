/*
 * $01EEF6 sor2_kind30_join_fight_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01E674 state $22), which reads no register
 * it leaves. Sound $0113 is compared through work RAM and port writes.
 *
 * @from 126200
 * @every 1
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u) == 0u) return;/OBJ_FLAGS_1E) \& 0x02u) == 0u) return;/
 * @mutant s/OBJ_FLAGS_DE) \& ~0x01u)/OBJ_FLAGS_DE) \& ~0x02u)/
 * @mutant s/sor2_r32(ENEMY_TALLY) + 2u/sor2_r32(ENEMY_TALLY) + 1u/
 * @mutant s/SOUND_JOIN = 0x0113u/SOUND_JOIN = 0x0114u/
 * @mutant s/MOVE_KIND = 0x02u/MOVE_KIND = 0x03u/
 * @mutant s/OBJ_MOVE_D6_BASE = 0xEDu/OBJ_MOVE_D6_BASE = 0xECu/
 * @mutant s/OBJ_MOVE_D0_SET = 0xECu/OBJ_MOVE_D0_SET = 0xEDu/
 * @mutant s/JOIN_WAIT = 0x1Eu/JOIN_WAIT = 0x1Fu/
 * @mutant s/STATE_FIGHT = 0x02u/STATE_FIGHT = 0x04u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_join_fight_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EEF6u, call, "sor2_kind30_join_fight_state", 2u)
