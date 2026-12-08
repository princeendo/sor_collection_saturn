/*
 * The game's end (M2.2c): after the last stage's last area, each player's
 * initials entry starts (or its panel is blanked), and the players run
 * their frames until both are out; then the ending's mode.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    P1_BUTTONS = 0xFFFFFC6Eu, /* word */
    P2_BUTTONS = 0xFFFFFC70u, /* word */
    MAIN_MODE = 0xFFFFFC00u,  /* word: the main loop's mode */
    MODE_ENDING = 0x1Cu,
    FADE_COLOURS = 0x00A5E0u, /* the colours faded in */
};

/*
 * @routine $008234
 *
 * The game's end (inside $008188, which goes on here after stage $10): the
 * initials entry starts for player 1 ($FFEF00) and player 2 ($FFF000)
 * ($0082A2). When either is still in a state (+$00 not 0): the colours at
 * $00A5E0 faded in ($001824: 16 colours at palette offset 0, 5 frames a
 * step), then, a frame at a time ($001A18), player 1's frame ($00B4CC,
 * with player 2 in A1 and $FFFC6E's buttons) and player 2's ($FFFC70's),
 * until both states are 0. Then the main loop's mode $FFFC00 = $1C (the
 * ending). The frames get the D3.B, D6.W and A6 the wait leaves
 * (sor2_wait_frames_left) and `d3`, the D3.B $008188 was given, in place
 * of the D3 the object pass leaves: in this loop a player is in state 0
 * (no handler), $3C (the initials, $00B83E), $38 (the continue prompt,
 * $00B742) or $3A ($00B522), and none of those reads D3. $008188's callers
 * read no register it leaves.
 */
void sor2_game_end(uint8_t d3) {
    sor2_end_initials_start(PLAYER1);
    sor2_end_initials_start(PLAYER2);
    if ((sor2_r16(PLAYER1) | sor2_r16(PLAYER2)) != 0u) {
        sor2_fade_in(FADE_COLOURS, 0u, 0x0Fu, 4u);
        sor2_left_t r = {d3, 0u, 0u, 0u, 0u, 0u};
        do {
            r = sor2_wait_frames_left(0u, r);
            r.d7 = sor2_r16(P1_BUTTONS);
            r = sor2_player_tick(PLAYER1, PLAYER2, r.d7, r);
            r.d7 = sor2_r16(P2_BUTTONS);
            r = sor2_player_tick(PLAYER2, PLAYER1, r.d7, r);
        } while ((sor2_r16(PLAYER1) | sor2_r16(PLAYER2)) != 0u);
    }
    sor2_w16(MAIN_MODE, MODE_ENDING);
}
