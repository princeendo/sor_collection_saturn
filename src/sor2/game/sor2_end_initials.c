/*
 * The game's end, for each player (M2.2c): the initials entry starts for
 * a score that ranks, or the player's panel is blanked.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_3A = 0x3Au,        /* word */
    OBJ_72 = 0x72u,        /* word */
    OBJ_HUD_CMD = 0x74u,   /* long: VDP write command of the player's HUD */
    STATE_INITIALS = 0x3Cu,
    STATE_IN_PLAY_LIMIT = 0x32u,
    VDP_DATA = 0xC00000u,
    TEXT_ENTER = 0x00BA80u, /* zero-terminated texts */
    TEXT_ROW2 = 0x00BA92u,
    TEXT_AT = 0x00FA0000u,  /* + the HUD command: the texts' first row */
    VDP_ROW = 0x00800000u,  /* a plane row further down */
};

/*
 * @routine $0082A2
 *
 * At the game's end, the player `self` (A2): already entering initials
 * (state $3C), nothing. In a state above $32 (unsigned), or with a score
 * that ranks in none of the ten table entries ($00BAA4), state 0 and its
 * panel blanked ($0080B0, jumped to). Otherwise the initials entry
 * starts: state $3C, +$3A and +$72 cleared, its lives and panel drawn
 * ($001CC4), and the two texts at $00BA80 and $00BA92 ($001AFC) at the
 * write commands +$74 + $00FA0000 and a row below. Its callers ($008238,
 * $008240) read no register it leaves.
 */
void sor2_end_initials_start(uint32_t self) {
    const uint16_t state = sor2_r16(self + OBJ_STATE);
    if (state == STATE_INITIALS) return;
    if (state > STATE_IN_PLAY_LIMIT || !sor2_score_ranks(self)) {
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_panel_blank(self);
        return;
    }
    sor2_w16(self + OBJ_STATE, STATE_INITIALS);
    sor2_w16(self + OBJ_3A, 0u);
    sor2_w16(self + OBJ_72, 0u);
    sor2_draw_lives(self);
    uint32_t cmd = sor2_r32(self + OBJ_HUD_CMD) + TEXT_AT;
    sor2_vdp_ctrl32(cmd);
    sor2_draw_text(TEXT_ENTER, VDP_DATA);
    cmd += VDP_ROW;
    sor2_vdp_ctrl32(cmd);
    sor2_draw_text(TEXT_ROW2, VDP_DATA);
}
