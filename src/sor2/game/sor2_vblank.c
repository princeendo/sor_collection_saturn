/*
 * The VBlank handler's ($00049A) per-mode work, which it dispatches through
 * the table at $0011B8 by the game mode $FFFC02 (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

/*
 * @routine $0011E4
 *
 * The modes with no VBlank work: a bare RTS that the table at $0011B8
 * names (JSR (A1) at $00054A); the main loop's mode table at $00118C
 * (JSR (A1) at $000490) runs on into it past its eleven entries. Its
 * callers read no register.
 */
void sor2_vblank_idle(void) {}
