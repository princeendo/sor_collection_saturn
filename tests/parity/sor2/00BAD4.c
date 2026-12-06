/*
 * $00BAD4 sor2_score_insert: the player in A2, from the end of the initials
 * entry ($00B9D8), which reads no register it leaves; work RAM is compared.
 * The route captures it after the ending, the route without the held life
 * once. Sweeps: the score word +$96 moved across the table (every place,
 * the last, and none), with $FFFC6B set; the word +$4C changed on a top
 * score.
 *
 * @every 1
 * @nohold-every 1
 * @sweep 96 -4096 4096 --step 256
 * @sweep 96 0 0 --set8 96 99 --set8 97 99 --set8 FFFC6B 02
 * @sweep 96 0 0 --set8 96 00 --set8 97 00 --set8 98 00
 * @sweep 96 0 3 --set8 96 02 --set8 97 00 --set8 98 01
 * @sweep 4C 1 2 --set8 96 99 --set8 97 99 --set8 FFFC6B 02
 * @mutant s/(uint16_t)(0x90u - at)/(uint16_t)(0x80u - at)/
 * @mutant s/to - 0x14u/to - 0x10u/
 * @mutant s/sor2_w8(p + 3u, sor2_r8(STAGE + 1u));/sor2_w8(p + 3u, sor2_r8(STAGE));/
 * @mutant s/sor2_w8(p + 9u, 0u);/sor2_w8(p + 9u, 1u);/
 * @mutant s/if (e == TABLE_ENTRIES) return;/if (e == TABLE_ENTRIES - 1u) return;/
 * @mutant s/sor2_w16(p + 10u, sor2_r16(self + OBJ_PLACE));/sor2_w16(p + 10u, sor2_r16(self + OBJ_PLACE + 2u));/
 * @mutant s/sor2_w8(p + 8u, sor2_r8(TABLE_6B));/sor2_w8(p + 8u, 0u);/
 * @mutant s/sor2_w8(p + 4u, sor2_r8(self + OBJ_KIND + 1u));/sor2_w8(p + 4u, sor2_r8(self + OBJ_KIND));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_score_insert(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00BAD4u, call, "sor2_score_insert", 2u)
