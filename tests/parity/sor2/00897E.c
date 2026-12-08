/*
 * $00897E sor2_stage_clear: no registers in. A replay ends at the first
 * frame wait, inside $008D9A; work RAM and the port writes up to it are
 * compared.
 *
 * The sweeps make each player enter again at the start ($0083E8, health
 * 0 with one life) or be out of the game (lives -1).
 *
 * Not checked: everything after the first frame wait (the HUD, the fade,
 * the bonuses, the camera, the tally); no capture starts there. The
 * bonus code follows the original instruction by instruction.
 *
 * @every 1
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00 --set8 FFEF82 00 --set8 FFEF83 01
 * @sweep FFFC22 0 0 --set8 FFF080 00 --set8 FFF081 00 --set8 FFF082 00 --set8 FFF083 01
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00 --set8 FFEF82 FF --set8 FFEF83 FF
 * @sweep FFFC22 0 0 --set8 FFF080 00 --set8 FFF081 00 --set8 FFF082 FF --set8 FFF083 FF
 * @mutant s/if (in_game(PLAYER2)) (void)sor2_end_life(PLAYER2);//
 * @mutant s/return (int16_t)sor2_r16(self + OBJ_LIVES) >= 0;/return (int16_t)sor2_r16(self + OBJ_LIVES) >= -1;/
 * @mutant s/clear_longs(OBJECTS, 0x180u);/clear_longs(OBJECTS, 0x17Fu);/
 * @mutant s/sor2_w8(SLOT_LINK, 0u);/sor2_w8(SLOT_LINK, 1u);/
 * @mutant s/sor2_sound_request(SOUND_CLEAR);/sor2_sound_request(0x010Au);/
 * @mutant s/sor2_w8(FADING, 0xFFu);/sor2_w8(FADING, 0x7Fu);/
 * @mutant s/sor2_w32(LETTERS, TITLE_LETTERS);/sor2_w32(LETTERS, 0x00008FE0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    (void)sor2_stage_clear();
    return true;
}

SOR2_PARITY_ENTRY(0x00897Eu, call, "sor2_stage_clear", 0u)
