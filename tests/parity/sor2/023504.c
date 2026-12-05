/*
 * $023504 sor2_story_next_scene: no register inputs; its caller
 * ($023564) reads no register. Work RAM is compared.
 *
 * @every 18
 * @sweep FFF320 0 4 --set8 FF910D FF --set8 FFF320 00 --set8 FFF321 3E
 * @mutant s/    sor2_w8(SCENE_WAIT, 0u);//
 * @mutant s/< (int16_t)SCENE_X_LIMIT/<= (int16_t)SCENE_X_LIMIT/
 * @mutant s/SCENE_SPEED = 0x5555u/SCENE_SPEED = 0x5554u/
 * @mutant s/SCENE_FRAMES = 0xB4u/SCENE_FRAMES = 0xB5u/
 * @mutant s/i < 4u; i++) sor2_w32/i < 3u; i++) sor2_w32/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_story_next_scene();
    return true;
}

SOR2_PARITY_ENTRY(0x023504u, call, "sor2_story_next_scene", 0u)
